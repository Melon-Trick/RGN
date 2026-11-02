#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>

#include "application.h"
#include "context.h"
#include "jolt_cohort_dynamics.h"
#include "jolt_context.h"
#include "jolt_scene_capture.h"
#include "observation/capture.h"
#include "observation/cohort.h"
#include "observation/jolt.h"
// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/PhysicsSystem.h>
namespace rgn::test_lab::physics_detail {
struct JoltCohortBranchSettings {
    JoltCohortBranchSettings(std::size_t snapshotBytes, float stepInterval, std::size_t threads)
        : maximumSnapshotBytes(snapshotBytes), interval(stepInterval), workerThreads(threads) {}
    std::size_t maximumSnapshotBytes;
    float interval;
    std::size_t workerThreads;
};
// Closed collective state/storage/phase owner. Composition supplies the dynamics
// implementation and fully pre-admitted metadata, payload and worker leases.
// No navigation algorithm, expected test history or public World capability.
// All accesses are serialized. Capture once, keep cumulative parent work, then
// calculate or apply one selected joint command under the existing source gate.
// Runtime registration outlives every pinned record and worker during teardown.
template <JoltCohortDynamicsContract Dynamics>
class JoltCohortBranch {
public:
    static constexpr std::size_t bodyCount = Dynamics::bodyCount;
    static constexpr std::size_t sceneBodyCount = bodyCount + 2; // terrain + obstacle
    using JourneyInputs = typename Dynamics::Inputs;
    using CapturedFrame = typename Dynamics::Frame;
    using Ids = typename Dynamics::Ids;
    // One closed worker is structural ownership, not a configurable fleet.
    // The host Owner may include additional admitted observer/history metadata.
    // This factory charges once before quotes/allocations; prepareJoltWorker and
    // source capture retain their existing independently charged operations.
    template <class Owner>
    [[nodiscard]] static std::unique_ptr<Owner>
    captureOwned(const JoltPhysicsContext& source,
                 const Ids& agents,
                 JourneyInputs input,
                 float sourceTime,
                 const JoltCohortBranchSettings& settings,
                 PhysicsBranchWork& work) {
        static_assert(std::is_base_of_v<JoltCohortBranch, Owner>);
        requireCohortBranch(work.admit(), "captured owner attempt charged before allocation");
        requireCohortBranch(std::isfinite(settings.interval) && settings.interval > 0,
                            "physical cohort interval must be finite and positive");
        const auto demand = joltWorkerRequirements(source, settings.workerThreads);
        constexpr auto limit = std::numeric_limits<std::size_t>::max();
        requireCohortBranch(settings.maximumSnapshotBytes <= limit - sizeof(Owner)
                                && demand.bytes
                                       <= limit - sizeof(Owner) - settings.maximumSnapshotBytes,
                            "physical cohort capture size must be representable");
        auto memory = std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(Owner)
                                                             + settings.maximumSnapshotBytes);
        PhysicsWorkerBudget workers{memory, 1, settings.workerThreads};
        auto storage = memory->tryReserve(sizeof(Owner) + settings.maximumSnapshotBytes);
        requireCohortBranch(storage.has_value(), "shared capture metadata/payload pre-admitted");
        auto worker = prepareJoltWorker(source, workers, work, settings.workerThreads);
        auto result = std::unique_ptr<Owner>(
            new Owner{std::move(memory), std::move(*storage), std::move(worker), work, settings});
        result->captureSource(source, agents, input, sourceTime, settings.maximumSnapshotBytes);
        return result;
    }
    // A native owner without a fixture's expected replay history. Uses the same
    // admitted factory, cumulative ledger and one-shot publication/application.
    [[nodiscard]] static std::unique_ptr<JoltCohortBranch>
    capture(const JoltPhysicsContext& source,
            const Ids& agents,
            JourneyInputs input,
            float sourceTime,
            const JoltCohortBranchSettings& settings,
            PhysicsBranchWork& work) {
        return captureOwned<JoltCohortBranch>(source, agents, input, sourceTime, settings, work);
    }
    ~JoltCohortBranch() {
        worker_->releaseSceneBodies(created_, listening_ ? &counter_ : nullptr);
    }
    JoltCohortBranch(const JoltCohortBranch&) = delete;
    JoltCohortBranch& operator=(const JoltCohortBranch&) = delete;
    JoltCohortBranch(JoltCohortBranch&&) = delete;
    JoltCohortBranch& operator=(JoltCohortBranch&&) = delete;
    // Linear replay borrow, scoped exactly to withReplay. Cannot be copied or
    // retained; the parent outlives the callback. Return owned facts only.
    class Replay final {
    public:
        Replay(const Replay&) = delete;
        Replay& operator=(const Replay&) = delete;
        Replay(Replay&&) = delete;
        Replay& operator=(Replay&&) = delete;
        ~Replay() = default;
        [[nodiscard]] CapturedFrame step(float time) {
            requireCohortBranch(owner_.work_.admit(),
                                "each detached step charged before physical work");
            static_cast<void>(Dynamics::step(
                *owner_.worker_, owner_.input_, owner_.agents_, time, owner_.counter_.interval()));
            return Dynamics::observe(*owner_.worker_, owner_.agents_);
        }

    private:
        friend class JoltCohortBranch;
        explicit Replay(JoltCohortBranch& owner) : owner_(owner) {}
        JoltCohortBranch& owner_;
    };
    template <class Consumer>
    decltype(auto) withReplay(Consumer&& consume) {
        using Result = std::invoke_result_t<Consumer, Replay&>;
        static_assert(!std::is_reference_v<Result>, "scoped replay borrow cannot escape");
        requireCohortBranch(!invoked_, "closed worker has one explicit replay operation");
        invoked_ = true;
        restoreRoot();
        Replay replay{*this};
        return std::invoke(std::forward<Consumer>(consume), replay);
    }
    [[nodiscard]] float sourceTime() const noexcept {
        return sourceTime_;
    }
    [[nodiscard]] std::size_t observedSteps() const noexcept {
        return counter_.calls();
    }
    [[nodiscard]] bool validSteps() const noexcept {
        return counter_.valid();
    }
    [[nodiscard]] CapturedFrame predict() {
        requireCohortBranch(!invoked_, "one closed shared prediction/replay operation");
        invoked_ = true;
        restoreRoot();
        requireCohortBranch(work_.admit(),
                            "one joint prediction step charged before worker writes");
        static_cast<void>(
            Dynamics::step(*worker_, input_, agents_, sourceTime_, counter_.interval()));
        return Dynamics::observe(*worker_, agents_);
    }
    // Explicit fitting session on this SAME closed root/worker/work ledger.
    // Each evaluation restores all body/contact/force state, then integrates
    // one complete joint command. It cannot follow single predict/replay or
    // any application attempt; no implicit source recapture or quota renewal.
    // The last successful evaluated commands are the sole applySource payload.
    // For E evaluations and S serialized bytes: O(E*S) restore copying plus E
    // solver Updates; O(1) added metadata, same admitted worker/payload. Jolt
    // traversal/locking/allocations and callbacks retain their separate costs.
    [[nodiscard]] CapturedFrame evaluate(std::array<Vec3, bodyCount> desired) {
        requireCohortBranch(
            fittingAvailable(),
            "fitting stays within its explicitly selected closed prediction session");
        invoked_ = fitting_ = true;
        failed_ = true; // A refused/throwing restore/step cannot expose an older candidate.
        restoreRoot();
        requireCohortBranch(work_.admit(),
                            "each joint fit integration charged before worker writes");
        auto input = input_;
        input.desired = desired;
        static_cast<void>(
            Dynamics::step(*worker_, input, agents_, sourceTime_, counter_.interval()));
        const auto frame = Dynamics::observe(*worker_, agents_);
        input_.desired = desired;
        failed_ = false;
        return frame;
    }
    // Calculation-phase availability only, never a live-source or execution grant.
    [[nodiscard]] bool fittingAvailable() const noexcept {
        return !applicationConsumed_ && !failed_ && (!invoked_ || fitting_);
    }
    [[nodiscard]] std::size_t snapshotBytes() const noexcept {
        return snapshotBytes_;
    }
    [[nodiscard]] std::shared_ptr<const RetainedMemoryBudget> memoryBudget() const {
        return memory_;
    }
    [[nodiscard]] PhysicsApplicationResult<PhysicsStepResult>
    applySource(JoltPhysicsContext& source, float time, PhysicsApplicationPermission permission) {
        return applySource(source, time, permission, []() noexcept {});
    }
    // Publication is already prepared and nonthrowing: no query, allocation,
    // reentry or body write. The source gate precedes this whole-cohort commit;
    // the existing Context then remains the only scene execution authority.
    template <class Publish>
        requires std::is_nothrow_invocable_v<Publish&>
    [[nodiscard]] PhysicsApplicationResult<PhysicsStepResult>
    applySource(JoltPhysicsContext& source,
                float time,
                PhysicsApplicationPermission permission,
                Publish&& publish) {
        // Owned bindings/commands stay immutable; every participating backend
        // body is revalidated before SceneJourney stages any physical force.
        return applyPhysicsAttempt(
            applicationConsumed_,
            work_,
            permission,
            [&]() -> PhysicsApplicationAdmission {
                if (failed_)
                    return PhysicsBranchFailure::poisoned;
                const auto checked =
                    validatePhysicsCohort(JoltCohortObservationSource{source, bindings_},
                                          time,
                                          captured_,
                                          observations_,
                                          work_);
                if (checked != PhysicsBranchFailure::none)
                    return checked;
                if constexpr (std::is_void_v<std::invoke_result_t<Publish&>>) {
                    std::invoke(publish);
                } else {
                    static_assert(std::same_as<std::invoke_result_t<Publish&>, bool>);
                    if (!std::invoke(publish))
                        return PhysicsApplicationRefusal::publicationRefused;
                }
                return PhysicsBranchFailure::none;
            },
            [&] { return Dynamics::step(source, input_, agents_, time, counter_.interval()); });
    }

private:
    struct ReplayBinding {
        JoltCohortBranch& owner;
        std::array<JPH::BodyID*, sceneBodyCount> slots;
        explicit ReplayBinding(JoltCohortBranch& scene) : owner(scene) {
            for (std::size_t i = 0; i < slots.size(); ++i)
                slots[i] = &owner.created_[i];
        }
        bool bound() const noexcept {
            return owner.listening_;
        }
        std::span<const CapturedJoltBody> sourceBodies() const {
            return owner.bodies_;
        }
        std::span<JPH::BodyID* const> bodySlots() const {
            return slots;
        }
        void beforeBinding(JPH::PhysicsSystem& worker) {
            requireCohortBranch(worker.GetNumBodies() == 0,
                                "closed binding starts from its already admitted empty worker");
        }
        void publishBinding(JPH::PhysicsSystem& worker) {
            owner.counter_.bindTo(worker);
            worker.AddStepListener(&owner.counter_);
            owner.listening_ = true;
        }
        bool restoreObservation() {
            owner.worker_->restoreSceneObservation(owner.roles_, owner.observation_);
            return Dynamics::sameFrame(Dynamics::observe(*owner.worker_, owner.agents_),
                                       owner.initial_);
        }
    };
    void restoreRoot() {
        requireCohortBranch(work_.admit(), "restore charged before worker writes");
        ReplayBinding binding{*this};
        const auto restored = worker_->restoreScene(binding, {snapshot_.get(), snapshotBytes_});
        requireCohortBranch(restored != JoltSceneReplayStatus::invalidBinding
                                && restored != JoltSceneReplayStatus::bodyCreationFailed,
                            "owned body settings/IDs restored into the admitted empty worker");
        requireCohortBranch(restored != JoltSceneReplayStatus::stateRestoreFailed,
                            "whole source solver/contact state restored from bounded bytes");
        requireCohortBranch(
            restored == JoltSceneReplayStatus::restored,
            "complete captured observation and contact pairs restored before any Update");
    }

protected:
    JoltCohortBranch(std::shared_ptr<RetainedMemoryBudget> memory,
                     RetainedMemoryBudget::Reservation storage,
                     std::unique_ptr<JoltPhysicsContext> worker,
                     PhysicsBranchWork& work,
                     const JoltCohortBranchSettings& settings)
        : JoltCohortBranch(std::move(memory),
                           std::move(storage),
                           std::move(worker),
                           work,
                           settings.maximumSnapshotBytes,
                           settings.interval) {}
    [[nodiscard]] CapturedFrame frameOf(const JoltPhysicsContext& source) const {
        return Dynamics::observe(source, agents_);
    }
    // Composition quotes its complete owner metadata plus the caller-selected
    // payload capacity before construction. No capacity/default is retained or
    // renewed: this owner captures its root once, then restores that exact prefix.
    JoltCohortBranch(std::shared_ptr<RetainedMemoryBudget> memory,
                     RetainedMemoryBudget::Reservation storage,
                     std::unique_ptr<JoltPhysicsContext> worker,
                     PhysicsBranchWork& work,
                     std::size_t capacity,
                     float interval)
        : work_(work), memory_(std::move(memory)), storage_(std::move(storage)),
          worker_(std::move(worker)), snapshot_(std::make_unique<std::byte[]>(capacity)),
          counter_(interval) {}
    void captureSource(const JoltPhysicsContext& source,
                       const std::array<JPH::BodyID, bodyCount>& agents,
                       JourneyInputs input,
                       float sourceTime,
                       std::size_t capacity) {
        for (std::size_t i = 0; i < bindings_.size(); ++i)
            bindings_[i] = {agents[i], input.masses[i], input.maximumAcceleration};
        std::sort(bindings_.begin(), bindings_.end(), [](const auto& a, const auto& b) {
            return a.body.GetIndexAndSequenceNumber() < b.body.GetIndexAndSequenceNumber();
        });
        captured_ = preparePhysicsCohortCapture(
            JoltCohortObservationSource{source, bindings_}, sourceTime, observations_, work_, [&] {
                saveSource(source, agents, input, sourceTime, capacity);
                return PhysicsBranchFailure::none;
            });
        requireCohortBranch(captured_.captured() && captured_.bodies == agents.size(),
                            "closed snapshot certified against one unchanged physical read-set");
    }
    void saveSource(const JoltPhysicsContext& source,
                    const std::array<JPH::BodyID, bodyCount>& agents,
                    JourneyInputs input,
                    float sourceTime,
                    std::size_t capacity) {
        requireCohortBranch(std::isfinite(sourceTime),
                            "source clock captured as an explicit finite fact");
        roles_ = source.sceneBodyRoles();
        std::array<JPH::BodyID, sceneBodyCount> ids;
        std::copy(roles_.begin(), roles_.end(), ids.begin());
        for (std::size_t i = 1; i < bodyCount; ++i)
            ids[i + 2] = agents[i];
        std::array<JoltBodyCaptureRequest, sceneBodyCount> requests;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            const auto motion = i == 0   ? JPH::EMotionType::Static
                                : i == 2 ? JPH::EMotionType::Kinematic
                                         : JPH::EMotionType::Dynamic;
            requests[i] = {ids[i], motion, input.masses[i < 3 ? 0 : i - 2]};
        }
        const auto saved =
            source.captureScene(*worker_, requests, bodies_, {snapshot_.get(), capacity});
        requireCohortBranch(
            saved.status != JoltSceneCaptureStatus::unsupportedTopology,
            "complete known source topology captured, with no omitted bodies/constraints");
        requireCohortBranch(saved.status != JoltSceneCaptureStatus::bodyCaptureFailed,
                            "same body capture contract used by the legacy branch");
        requireCohortBranch(saved.status == JoltSceneCaptureStatus::captured,
                            "bounded complete snapshot retains the unchanged source epoch");
        snapshotBytes_ = saved.bytes;
        agents_ = agents;
        input_ = input;
        sourceTime_ = sourceTime;
        observation_ = source.state;
        initial_ = Dynamics::observe(source, agents);
    }

private:
    test_runtime::JoltRuntimeLease runtime_;
    PhysicsBranchWork& work_;
    std::shared_ptr<RetainedMemoryBudget> memory_;
    RetainedMemoryBudget::Reservation storage_;
    std::unique_ptr<JoltPhysicsContext> worker_;
    std::array<CapturedJoltBody, sceneBodyCount> bodies_;
    std::array<JPH::BodyID, sceneBodyCount> created_;
    std::array<JPH::BodyID, 3> roles_;
    Ids agents_;
    CapturedFrame initial_;
    PhysicsCohortObservation captured_;
    std::array<PhysicsBodyObservation, bodyCount> observations_;
    std::array<JoltBodyObservationBinding, bodyCount> bindings_;
    std::unique_ptr<std::byte[]> snapshot_;
    std::size_t snapshotBytes_{};
    PhysicsState observation_;
    JourneyInputs input_;
    float sourceTime_{};
    JoltCohortStepObserver counter_;
    bool listening_{}, invoked_{}, applicationConsumed_{}, fitting_{}, failed_{};
};

} // namespace rgn::test_lab::physics_detail
