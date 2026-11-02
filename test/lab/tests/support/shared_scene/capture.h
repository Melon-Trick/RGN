#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <array>
#include <atomic>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>

#include "../../../src/physics/application.h"
#include "../../../src/physics/context.h"
#include "../../../src/physics/jolt_context.h"
#include "../../../src/physics/jolt_scene_capture.h"
#include "../../../src/physics/observation/capture.h"
#include "../../../src/physics/observation/cohort.h"
#include "../../../src/physics/observation/jolt.h"
#include "../../../src/physics/step_preparation.h"
#include "../jolt_cohort_observation_contract.h"
#include "../jolt_context_access.h"
#include "../world_inputs_contract.h"

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Collision/CollisionGroup.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/PhysicsStepListener.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::test::shared_scene {
using namespace physics_detail;
constexpr std::size_t bodyCount = 3;
constexpr std::size_t ticks = 64;
constexpr float interval = 1.F / 32;

Vec3 fromJolt(const auto& value) {
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
}
inline JPH::Vec3 toJolt(Vec3 value) {
    return {value.x, value.z, value.y};
}
// Before-step callback facts only: no body writes, locks, navigation or reentry.
// The owning fixture removes this borrowed listener before destroying it.
struct StepCounter final : JPH::PhysicsStepListener {
    const JPH::PhysicsSystem* expected{};
    std::atomic_size_t calls;
    std::atomic_bool invalid;
    void OnStep(const JPH::PhysicsStepListenerContext& context) override {
        calls.fetch_add(1, std::memory_order_relaxed);
        if (context.mPhysicsSystem != expected || context.mDeltaTime != interval
            || !context.mIsFirstStep || !context.mIsLastStep)
            invalid.store(true, std::memory_order_relaxed);
    }
};
struct Result {
    std::array<Vec3, bodyCount> positions, velocities;
    std::size_t contacts{}, callbacks{}, terrainContacts{};
    float minimumSeparation{std::numeric_limits<float>::max()};
};
struct JourneyInputs {
    std::array<Vec3, bodyCount> desired;
    std::array<float, bodyCount> masses;
    float maximumAcceleration;
};
// The same immediate physical command path drives source and captured worker.
// This fixture adapter owns no body, permission, navigation or additional Update.
struct SceneJourney {
    JourneyInputs input_;
    JoltPhysicsContext& context_;
    const std::array<JPH::BodyID, bodyCount>& ids_;
    std::array<PreparedPhysicsStep, bodyCount> prepare(float time) const {
        std::array<PreparedPhysicsStep, bodyCount> commands;
        const auto primary = context_.actuationObservation();
        requireInputs(primary.has_value(), "primary actuator observed before staging");
        const auto prepared = context_.prepareStep(*primary, input_.desired[0], time, interval);
        requireInputs(std::holds_alternative<PreparedPhysicsStep>(prepared),
                      "primary command admitted before any staging");
        commands[0] = std::get<PreparedPhysicsStep>(prepared);
        const auto& physics = JoltPhysicsContextTestAccess::backend(context_);
        for (std::size_t i = 1; i < bodyCount; ++i) {
            const JPH::BodyLockRead lock(physics.GetBodyLockInterface(), ids_[i]);
            requireInputs(lock.Succeeded(), "extra actuator observed before staging");
            requireInputs(lock.GetBody().GetMotionProperties()->GetInverseMass()
                              == 1.F / input_.masses[i],
                          "extra body has its requested physical mass");
            const auto servo =
                prepareVelocityServo(fromJolt(lock.GetBody().GetLinearVelocity()),
                                     input_.desired[i],
                                     lock.GetBody().GetMotionProperties()->GetLinearDamping(),
                                     input_.maximumAcceleration,
                                     input_.masses[i],
                                     interval);
            requireInputs(servo.prepared(), "same pure servo proposes the extra agent force");
            commands[i] = {servo.force, {}, input_.desired[i] != Vec3{}, interval};
        }
        return commands;
    }
    PhysicsStepResult step(float time) {
        const auto commands = prepare(time);
        JoltPhysicsContextTestAccess::editBackend(context_, [&](JPH::PhysicsSystem& physics) {
            auto& bodies = physics.GetBodyInterface();
            for (std::size_t i = 1; i < bodyCount; ++i)
                bodies.AddForce(ids_[i],
                                toJolt(commands[i].force),
                                commands[i].activate ? JPH::EActivation::Activate
                                                     : JPH::EActivation::DontActivate);
        });
        const auto receipt = context_.applyStep(commands[0]);
        requireInputs(
            receipt.succeeded() && receipt.observation.finite()
                && receipt.elapsedSeconds == static_cast<double>(interval),
            "production primary step advances all staged bodies once and returns actual facts");
        return receipt;
    }
    void sample(Result& result) const {
        const auto& physics = JoltPhysicsContextTestAccess::backend(context_);
        const auto& bodies = physics.GetBodyInterface();
        for (std::size_t i = 0; i < bodyCount; ++i) {
            result.positions[i] = fromJolt(bodies.GetPosition(ids_[i]));
            result.velocities[i] = fromJolt(bodies.GetLinearVelocity(ids_[i]));
            requireInputs(result.positions[i].finite() && result.velocities[i].finite(),
                          "all physical observations finite after joined Update");
            for (std::size_t j = 0; j < i; ++j) {
                result.contacts += physics.WereBodiesInContact(ids_[i], ids_[j]) ? 1U : 0U;
                const auto separation = distance(result.positions[i], result.positions[j]);
                if (separation < result.minimumSeparation)
                    result.minimumSeparation = separation;
            }
        }
    }
};
using CapturedFrame = test::cohort_observation::CapturedFrame<bodyCount>;
using test::cohort_observation::capturedFrame;
using test::cohort_observation::sameCapturedFrame;
// Test owner of the same body/state adapter used by JoltPhysicsBranch. A real
// reservation precedes metadata/payload/worker allocation. No source reference
// escapes capture; inputs, IDs, sidecars and comparison frames are owned values.
class CapturedScene final {
public:
    static std::unique_ptr<CapturedScene> capture(const JoltPhysicsContext& source,
                                                  const std::array<JPH::BodyID, bodyCount>& agents,
                                                  JourneyInputs input,
                                                  float sourceTime,
                                                  PhysicsBranchWork& work) {
        requireInputs(work.admit(), "captured owner attempt charged before allocation");
        const auto demand = joltWorkerRequirements(source, 0);
        auto memory =
            std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(CapturedScene) + capacity);
        PhysicsWorkerBudget workers{memory, 1, 0};
        auto storage = memory->tryReserve(sizeof(CapturedScene) + capacity);
        requireInputs(storage.has_value(), "shared capture metadata/payload pre-admitted");
        auto worker = prepareJoltWorker(source, workers, work, 0);
        auto result = std::unique_ptr<CapturedScene>(
            new CapturedScene{std::move(memory), std::move(*storage), std::move(worker), work});
        result->captureSource(source, agents, input, sourceTime);
        return result;
    }
    ~CapturedScene() {
        JoltPhysicsContextTestAccess::editBackend(*worker_, [&](JPH::PhysicsSystem& physics) {
            if (listening_)
                physics.RemoveStepListener(&counter_);
            auto& bodies = physics.GetBodyInterface();
            for (const auto id : created_)
                if (!id.IsInvalid()) {
                    bodies.RemoveBody(id);
                    bodies.DestroyBody(id);
                }
        });
        JoltPhysicsContextTestAccess::installCapturedRoles(*worker_, {}, {});
    }
    CapturedScene(const CapturedScene&) = delete;
    CapturedScene& operator=(const CapturedScene&) = delete;
    CapturedScene(CapturedScene&&) = delete;
    CapturedScene& operator=(CapturedScene&&) = delete;
    void record(std::size_t index, const JoltPhysicsContext& source) {
        requireInputs(index < expected_.size(), "bounded source comparison frame");
        expected_[index] = capturedFrame(source, agents_);
    }
    void replay() {
        requireInputs(!invoked_, "closed worker has one explicit replay operation");
        invoked_ = true;
        restoreRoot();
        SceneJourney journey{input_, *worker_, agents_};
        for (std::size_t i = 0; i < expected_.size(); ++i) {
            requireInputs(work_.admit(), "each detached step charged before physical work");
            journey.step(sourceTime_ + static_cast<float>(i) * interval);
            const auto actual = capturedFrame(*worker_, agents_);
            const auto& expected = expected_[i];
            requireInputs(
                sameCapturedFrame(actual, expected),
                "detached replay retains all agent observations/contact pairs and primary sidecars "
                "exactly");
        }
        requireInputs(counter_.calls.load(std::memory_order_relaxed) == expected_.size()
                          && !counter_.invalid.load(std::memory_order_relaxed),
                      "one real worker Update per detached frame, no hidden retry");
    }
    [[nodiscard]] CapturedFrame predict() {
        requireInputs(!invoked_, "one closed shared prediction/replay operation");
        invoked_ = true;
        restoreRoot();
        requireInputs(work_.admit(), "one joint prediction step charged before worker writes");
        SceneJourney{input_, *worker_, agents_}.step(sourceTime_);
        return capturedFrame(*worker_, agents_);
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
        requireInputs(fittingAvailable(),
                      "fitting stays within its explicitly selected closed prediction session");
        invoked_ = fitting_ = true;
        failed_ = true; // A refused/throwing restore/step cannot expose an older candidate.
        restoreRoot();
        requireInputs(work_.admit(), "each joint fit integration charged before worker writes");
        auto input = input_;
        input.desired = desired;
        SceneJourney{input, *worker_, agents_}.step(sourceTime_);
        const auto frame = capturedFrame(*worker_, agents_);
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
            [&] { return SceneJourney{input_, source, agents_}.step(time); });
    }

private:
    struct ReplayBinding {
        CapturedScene& owner;
        std::array<JPH::BodyID*, 5> slots;
        explicit ReplayBinding(CapturedScene& scene) : owner(scene) {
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
            requireInputs(worker.GetNumBodies() == 0,
                          "closed binding starts from its already admitted empty worker");
        }
        void publishBinding(JPH::PhysicsSystem& worker) {
            owner.counter_.expected = &worker;
            worker.AddStepListener(&owner.counter_);
            owner.listening_ = true;
        }
        bool restoreObservation() {
            JoltPhysicsContextTestAccess::installCapturedRoles(
                *owner.worker_, owner.roles_, owner.observation_);
            return sameCapturedFrame(capturedFrame(*owner.worker_, owner.agents_), owner.initial_);
        }
    };
    void restoreRoot() {
        requireInputs(work_.admit(), "restore charged before worker writes");
        JoltPhysicsContextTestAccess::editBackend(*worker_, [&](JPH::PhysicsSystem& physics) {
            ReplayBinding binding{*this};
            const auto restored =
                restoreCapturedJoltScene(physics, binding, {snapshot_.get(), snapshotBytes_});
            requireInputs(restored != JoltSceneReplayStatus::invalidBinding
                              && restored != JoltSceneReplayStatus::bodyCreationFailed,
                          "owned body settings/IDs restored into the admitted empty worker");
            requireInputs(restored != JoltSceneReplayStatus::stateRestoreFailed,
                          "whole source solver/contact state restored from bounded bytes");
            requireInputs(
                restored == JoltSceneReplayStatus::restored,
                "complete captured observation and contact pairs restored before any Update");
        });
    }
    static constexpr std::size_t capacity = 16384;
    CapturedScene(std::shared_ptr<RetainedMemoryBudget> memory,
                  RetainedMemoryBudget::Reservation storage,
                  std::unique_ptr<JoltPhysicsContext> worker,
                  PhysicsBranchWork& work)
        : work_(work), memory_(std::move(memory)), storage_(std::move(storage)),
          worker_(std::move(worker)), snapshot_(std::make_unique<std::byte[]>(capacity)) {}
    void captureSource(const JoltPhysicsContext& source,
                       const std::array<JPH::BodyID, bodyCount>& agents,
                       JourneyInputs input,
                       float sourceTime) {
        for (std::size_t i = 0; i < bindings_.size(); ++i)
            bindings_[i] = {agents[i], input.masses[i], input.maximumAcceleration};
        test::cohort_observation::order(bindings_);
        captured_ = preparePhysicsCohortCapture(
            JoltCohortObservationSource{source, bindings_}, sourceTime, observations_, work_, [&] {
                saveSource(source, agents, input, sourceTime);
                return PhysicsBranchFailure::none;
            });
        requireInputs(captured_.captured() && captured_.bodies == agents.size(),
                      "closed snapshot certified against one unchanged physical read-set");
    }
    void saveSource(const JoltPhysicsContext& source,
                    const std::array<JPH::BodyID, bodyCount>& agents,
                    JourneyInputs input,
                    float sourceTime) {
        requireInputs(std::isfinite(sourceTime),
                      "source clock captured as an explicit finite fact");
        const auto& physics = JoltPhysicsContextTestAccess::backend(source);
        const auto& worker = JoltPhysicsContextTestAccess::backend(*worker_);
        roles_ = JoltPhysicsContextTestAccess::roles(source);
        const std::array ids{roles_[0], roles_[1], roles_[2], agents[1], agents[2]};
        requireInputs(
            physics.GetNumBodies() == ids.size() && physics.GetConstraints().empty(),
            "complete known source topology captured, with no omitted bodies/constraints");
        const auto stamp = source.sourceStamp();
        for (std::size_t i = 0; i < ids.size(); ++i) {
            const auto motion = i == 0   ? JPH::EMotionType::Static
                                : i == 2 ? JPH::EMotionType::Kinematic
                                         : JPH::EMotionType::Dynamic;
            const auto mass = input.masses[i < 3 ? 0 : i - 2];
            requireInputs(
                captureJoltBody(physics, {ids[i], motion, mass}, worker.GetMaxBodies(), bodies_[i]),
                "same body capture contract used by the legacy branch");
        }
        const auto saved = captureJoltSceneState(physics, {snapshot_.get(), capacity});
        requireInputs(saved.has_value() && source.currentSource(stamp),
                      "bounded complete snapshot retains the unchanged source epoch");
        snapshotBytes_ = *saved;
        agents_ = agents;
        input_ = input;
        sourceTime_ = sourceTime;
        observation_ = source.state;
        initial_ = capturedFrame(source, agents);
    }
    test_runtime::JoltRuntimeLease runtime_;
    PhysicsBranchWork& work_;
    std::shared_ptr<RetainedMemoryBudget> memory_;
    RetainedMemoryBudget::Reservation storage_;
    std::unique_ptr<JoltPhysicsContext> worker_;
    std::array<CapturedJoltBody, 5> bodies_;
    std::array<JPH::BodyID, 5> created_;
    std::array<JPH::BodyID, 3> roles_, agents_;
    std::array<CapturedFrame, ticks / 2> expected_;
    CapturedFrame initial_;
    PhysicsCohortObservation captured_;
    std::array<PhysicsBodyObservation, bodyCount> observations_;
    std::array<JoltBodyObservationBinding, bodyCount> bindings_;
    std::unique_ptr<std::byte[]> snapshot_;
    std::size_t snapshotBytes_{};
    PhysicsState observation_;
    JourneyInputs input_;
    float sourceTime_{};
    StepCounter counter_;
    bool listening_{}, invoked_{}, applicationConsumed_{}, fitting_{}, failed_{};
};

} // namespace rgn::test_lab::test::shared_scene
