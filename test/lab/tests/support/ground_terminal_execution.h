#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>

#include <concepts>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/world_attempt.h"
#include "ground_continuation.h"
#include "ground_step_admission.h"
#include "ground_terminal_candidate.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
template <class Attempt>
concept GroundTerminalAttempt = requires(Attempt& attempt,
                                         PhysicsWorld& world,
                                         Vec3 request,
                                         float time,
                                         float interval,
                                         physics_detail::PhysicsApplicationPermission permission,
                                         const physics_detail::PhysicsSourceStamp& stamp) {
    requires physics_detail::LinearPhysicsBranch<
        std::remove_reference_t<decltype(attempt.preview())>>;
    {
        attempt.apply(world, request, time, interval, permission)
    } -> std::same_as<physics_detail::PhysicsWorldApplication>;
    { attempt.continuesSource(stamp) } -> std::same_as<bool>;
    {
        attempt.acknowledgedSource()
    } -> std::same_as<std::optional<physics_detail::PhysicsSourceStamp>>;
};
enum class GroundTerminalPhase {
    ready,
    completed,
    refused,
    prepared
};
enum class GroundTerminalStepStatus {
    advanced,
    completed,
    horizonRejected,
    certificateRejected,
    applicationRejected,
    responseMismatch,
    unavailable,
    admissionRejected,
    prepared
};
struct GroundTerminalStepResult {
    GroundTerminalStepStatus status{GroundTerminalStepStatus::unavailable};
    physics_detail::PhysicsContinuationCertificate certificate;
    std::optional<physics_detail::PhysicsWorldApplication> application;
    Vec3 sourceVelocity;
    [[nodiscard]] const PhysicsStepResult* physics() const noexcept {
        return application ? std::get_if<PhysicsStepResult>(&*application) : nullptr;
    }
    [[nodiscard]] bool succeeded() const noexcept {
        return status == GroundTerminalStepStatus::advanced
               || status == GroundTerminalStepStatus::completed;
    }
};

// Owned command facts from the first step of a complete certified replay.
// No source borrow, publication authority or permission; interval is the SAME
// immutable sequence interval, never a default. Source acceleration is the
// exact backward observation used by the full replay, not a fitted estimate.
// Presence requires full replay.
struct GroundPreparedTerminalCommand {
    Vec3 velocity;
    float interval;
    Vec3 sourceAcceleration;
};

// Private synchronous protocol for one already prepared command sequence, not a
// second body authority. Caller keeps the SAME World/profile/support alive and
// unmoved, serializes the complete sequence, and forbids mutation/reentry between
// steps except through its acknowledged applications. No source refresh grant.
// First source must remain unchanged from preparation under caller serialization;
// it may reuse that attempt. Subsequent attempts capture the preceding factual
// acknowledgement under the same parent ledger. One active sequence per body.
// Each step rechecks the WHOLE remaining continuation before that attempt's sole
// apply. The caller owns permission, clock/actual-derivative acknowledgement and
// navigation publication. Even completed failed receipts consume their interval;
// no receipt after a throw means no external rollback may be assumed.
//
// Mark refused BEFORE invoking any callback/backend. Refusal/throw is terminal:
// repeated step() does no work and cannot implicitly recapture or retry. Raw
// physics/application and replay failures remain available separately. A complete
// actual receipt must equal the predicted first receipt before advancing.
// Retain the successful apply's opaque identity/version, never a World/backend.
// The next charged capture must continue THAT source, not merely the same pose.
// O(1) fact comparisons/copies, no new work operation, callback or allocation.
// A change terminates the sequence before replay; the caller must observe and
// authorize a new composition explicitly, never renew this execution in place.
// For H commands and a sequence value of V bytes: O(H^2) replay orchestration,
// O(V) owned command storage plus fixed certificate/state values. Default V=O(D)
// for D=7 actuators, without own allocation/World/worker borrow. Sequence access,
// copy, backend/callback/allocation/reclamation costs retain their owners.
// Conservative test protocol; no optimization or CPU gain claimed.
template <physics_detail::PhysicsCommandSequence Sequence,
          GroundTerminalRule Rule = GroundArrivalRule>
class GroundTerminalExecution final {
public:
    GroundTerminalExecution(const GroundSequenceCandidate<Sequence, Rule>& candidate,
                            std::size_t remainingFrames)
        : sequence_(candidate.sequence) {
        if (!candidate.certificate.accepted()) {
            initial_ = GroundTerminalStepStatus::certificateRejected;
            initialCertificate_ = candidate.certificate;
        } else if (sequence_.size() > remainingFrames)
            initial_ = GroundTerminalStepStatus::horizonRejected;
        else
            phase_ = GroundTerminalPhase::ready;
    }
    ~GroundTerminalExecution() = default;
    GroundTerminalExecution(const GroundTerminalExecution&) = delete;
    GroundTerminalExecution& operator=(const GroundTerminalExecution&) = delete;
    GroundTerminalExecution(GroundTerminalExecution&&) = delete;
    GroundTerminalExecution& operator=(GroundTerminalExecution&&) = delete;
    [[nodiscard]] GroundTerminalPhase phase() const noexcept {
        return phase_;
    }
    [[nodiscard]] std::size_t consumed() const noexcept {
        return consumed_;
    }
    // Synchronous noncopyable lease: executor and attempt MUST outlive it.
    // Owned forecast/source/command facts may be inspected without applying.
    // Abandonment or a second preparation terminates this executor, without
    // work refund or World effect. No pointers escape to an agent or callback.
    // apply consumes the lease BEFORE admission/backend callbacks; repeat calls
    // return unavailable without a receipt or another operation. Raw failures,
    // completed failed intervals and post-effect exceptions keep old semantics.
    // O(1) own stack/value metadata, no allocation; replay, sequence access,
    // callbacks, backend/allocation/reclamation retain their separate costs.
    template <GroundTerminalAttempt Attempt>
    class PreparedStep final {
        // C++20 non-aggregate passkey; only this execution owner can create it.
        // The public forwarding constructor lets std::optional construct in
        // caller-owned storage without exposing a general construction grant.
        struct ConstructionKey {
        private:
            ConstructionKey() = default;
            friend class GroundTerminalExecution<Sequence, Rule>;
        };

    public:
        PreparedStep(ConstructionKey,
                     GroundTerminalExecution& owner,
                     Attempt& attempt,
                     GroundPhysicalContinuation<Rule>& policy,
                     Vec3 acceleration)
            : PreparedStep(owner, attempt, policy, acceleration) {}
        ~PreparedStep() {
            if (active_ && result_.status == GroundTerminalStepStatus::prepared
                && owner_.phase_ == GroundTerminalPhase::prepared)
                owner_.phase_ = GroundTerminalPhase::refused;
        }
        PreparedStep(const PreparedStep&) = delete;
        PreparedStep& operator=(const PreparedStep&) = delete;
        PreparedStep(PreparedStep&&) = delete;
        PreparedStep& operator=(PreparedStep&&) = delete;
        [[nodiscard]] bool prepared() const noexcept {
            return active_ && result_.status == GroundTerminalStepStatus::prepared
                   && owner_.phase_ == GroundTerminalPhase::prepared;
        }
        [[nodiscard]] const GroundTerminalStepResult& result() const noexcept {
            return result_;
        }
        [[nodiscard]] const std::optional<physics_detail::PhysicsLinearBranchSource>&
        source() const noexcept {
            return source_;
        }
        [[nodiscard]] const std::optional<GroundPreparedTerminalCommand>& command() const noexcept {
            return command_;
        }
        [[nodiscard]] GroundTerminalStepResult
        apply(PhysicsWorld& world,
              physics_detail::PhysicsApplicationPermission permission,
              const IGroundStepAdmission* admission = nullptr) {
            if (!active_)
                return {};
            active_ = false;
            if (result_.status != GroundTerminalStepStatus::prepared)
                return result_;
            if (owner_.phase_ != GroundTerminalPhase::prepared)
                return {};
            owner_.phase_ = GroundTerminalPhase::refused;
            if (!admitGroundStep(admission,
                                 {source_->observation,
                                  result_.certificate.first.value().observation.position,
                                  source_->simulationTime,
                                  owner_.sequence_.interval(),
                                  GroundStepKind::sequence})) {
                result_.status = GroundTerminalStepStatus::admissionRejected;
                return result_;
            }
            result_ =
                owner_.applyPrepared(attempt_, world, *source_, permission, std::move(result_));
            return result_;
        }

    private:
        friend class GroundTerminalExecution<Sequence, Rule>;
        PreparedStep(GroundTerminalExecution& owner,
                     Attempt& attempt,
                     GroundPhysicalContinuation<Rule>& policy,
                     Vec3 acceleration)
            : owner_(owner), attempt_(attempt) {
            result_ = owner_.prepareStep(attempt_, policy, acceleration, source_, command_);
        }
        GroundTerminalExecution& owner_;
        Attempt& attempt_;
        GroundTerminalStepResult result_;
        std::optional<physics_detail::PhysicsLinearBranchSource> source_;
        std::optional<GroundPreparedTerminalCommand> command_;
        bool active_{true};
    };

    template <GroundTerminalAttempt Attempt>
    [[nodiscard]] PreparedStep<Attempt>
    prepare(Attempt& attempt, GroundPhysicalContinuation<Rule> policy, Vec3 acceleration) {
        return PreparedStep<Attempt>{*this, attempt, policy, acceleration};
    }
    // Binding facts only, never freshness or application permission. O(1)
    // reference identity checks, no callback, allocation or work operation.
    template <GroundTerminalAttempt Attempt>
    [[nodiscard]] bool owns(const PreparedStep<Attempt>& step,
                            const Attempt& attempt) const noexcept {
        return &step.owner_ == this && &step.attempt_ == &attempt;
    }

    // Materialize this SAME nonmovable lease in an EMPTY caller-owned slot.
    // Owner and attempt outlive the slot; no policy/controller view is retained.
    // This permits preparation inside a synchronous Service callback and later
    // host application, after that callback returns. No heap, move, new source,
    // replay path or authority is added. Empty-slot construction exceptions leave
    // it empty; existing preparation failures/work keep their original semantics.
    // Occupied storage is never destroyed/rebound. This execution's pending
    // authority becomes terminal, while a foreign lease/owner stays untouched.
    // Clearing a slot is explicit abandonment, never a work refund or renewal.
    // O(1) own storage/checks in addition to existing preparation and sequence/
    // policy/backend/callback/allocation/reclamation costs. No CPU gain claimed.
    template <GroundTerminalAttempt Attempt>
    void prepareInto(std::optional<PreparedStep<Attempt>>& destination,
                     Attempt& attempt,
                     GroundPhysicalContinuation<Rule> policy,
                     Vec3 acceleration) {
        if (destination) {
            if (phase_ == GroundTerminalPhase::ready || phase_ == GroundTerminalPhase::prepared)
                phase_ = GroundTerminalPhase::refused;
            throw std::logic_error("terminal preparation requires an empty owned slot");
        }
        destination.emplace(typename PreparedStep<Attempt>::ConstructionKey{},
                            *this,
                            attempt,
                            policy,
                            acceleration);
    }

    // Original compatibility composition: one policy value, identical replay,
    // admission, final command access and actual apply order. No second path.
    template <GroundTerminalAttempt Attempt>
    [[nodiscard]] GroundTerminalStepResult
    step(Attempt& attempt,
         PhysicsWorld& world,
         GroundPhysicalContinuation<Rule> policy,
         Vec3 acceleration,
         physics_detail::PhysicsApplicationPermission permission,
         const IGroundStepAdmission* admission = nullptr) {
        PreparedStep<Attempt> prepared{*this, attempt, policy, acceleration};
        return prepared.apply(world, permission, admission);
    }

private:
    template <GroundTerminalAttempt Attempt>
    [[nodiscard]] GroundTerminalStepResult
    prepareStep(Attempt& attempt,
                GroundPhysicalContinuation<Rule>& policy,
                Vec3 acceleration,
                std::optional<physics_detail::PhysicsLinearBranchSource>& captured,
                std::optional<GroundPreparedTerminalCommand>& command) {
        GroundTerminalStepResult result;
        if (phase_ != GroundTerminalPhase::ready) {
            if (phase_ == GroundTerminalPhase::prepared)
                phase_ = GroundTerminalPhase::refused;
            result.status = initial_;
            if (initialCertificate_)
                result.certificate = *initialCertificate_;
            return result;
        }
        phase_ = GroundTerminalPhase::refused;
        initial_ = GroundTerminalStepStatus::unavailable;
        if (acknowledgedSource_ && !attempt.continuesSource(*acknowledgedSource_)) {
            result.certificate.failure = physics_detail::PhysicsContinuationFailure::replay;
            result.certificate.replay.failure = physics_detail::PhysicsBranchFailure::staleSource;
            result.status = GroundTerminalStepStatus::certificateRejected;
            return result;
        }
        captured = attempt.preview().linearSource();
        if (!captured) {
            result.certificate.failure = physics_detail::PhysicsContinuationFailure::replay;
            result.certificate.replay.failure =
                physics_detail::PhysicsBranchFailure::unsupportedSource;
            result.status = GroundTerminalStepStatus::certificateRejected;
            return result;
        }
        const auto& source = *captured;
        result.sourceVelocity = source.observation.velocity;
        const auto interval = sequence_.interval();
        result.certificate = physics_detail::certifyPhysicsContinuation(
            attempt.preview(),
            source.observation,
            acceleration,
            sequence_.size() - consumed_,
            interval,
            [&](std::size_t i) {
                const auto request = sequence_.at(consumed_ + i);
                if (i == 0)
                    command = GroundPreparedTerminalCommand{request, interval, acceleration};
                return request;
            },
            policy);
        if (!result.certificate.accepted()) {
            command.reset();
            result.status = GroundTerminalStepStatus::certificateRejected;
            return result;
        }
        phase_ = GroundTerminalPhase::prepared;
        result.status = GroundTerminalStepStatus::prepared;
        return result;
    }
    template <GroundTerminalAttempt Attempt>
    [[nodiscard]] GroundTerminalStepResult
    applyPrepared(Attempt& attempt,
                  PhysicsWorld& world,
                  const physics_detail::PhysicsLinearBranchSource& source,
                  physics_detail::PhysicsApplicationPermission permission,
                  GroundTerminalStepResult result) {
        result.application = attempt.apply(world,
                                           sequence_.at(consumed_),
                                           source.simulationTime,
                                           sequence_.interval(),
                                           permission);
        const auto* actual = result.physics();
        if (actual && actual->completed())
            ++consumed_;
        if (!actual || !actual->succeeded()) {
            result.status = GroundTerminalStepStatus::applicationRejected;
            return result;
        }
        if (!sameInputState(actual->observation, result.certificate.first.value().observation)) {
            result.status = GroundTerminalStepStatus::responseMismatch;
            return result;
        }
        acknowledgedSource_ = attempt.acknowledgedSource();
        if (!acknowledgedSource_) {
            result.certificate.failure = physics_detail::PhysicsContinuationFailure::replay;
            result.certificate.replay.failure = physics_detail::PhysicsBranchFailure::invalidSource;
            result.status = GroundTerminalStepStatus::certificateRejected;
            return result;
        }
        phase_ = consumed_ == sequence_.size() ? GroundTerminalPhase::completed
                                               : GroundTerminalPhase::ready;
        result.status = phase_ == GroundTerminalPhase::completed
                            ? GroundTerminalStepStatus::completed
                            : GroundTerminalStepStatus::advanced;
        return result;
    }

    Sequence sequence_;
    std::size_t consumed_{};
    GroundTerminalPhase phase_{GroundTerminalPhase::refused};
    GroundTerminalStepStatus initial_{GroundTerminalStepStatus::unavailable};
    std::optional<physics_detail::PhysicsContinuationCertificate> initialCertificate_;
    std::optional<physics_detail::PhysicsSourceStamp> acknowledgedSource_;
};
} // namespace rgn::test_lab::test::ground
