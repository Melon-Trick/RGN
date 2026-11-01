#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>

#include <concepts>
#include <cstddef>
#include <optional>
#include <type_traits>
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
    refused
};
enum class GroundTerminalStepStatus {
    advanced,
    completed,
    horizonRejected,
    certificateRejected,
    applicationRejected,
    responseMismatch,
    unavailable,
    admissionRejected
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
    template <GroundTerminalAttempt Attempt>
    [[nodiscard]] GroundTerminalStepResult
    step(Attempt& attempt,
         PhysicsWorld& world,
         GroundPhysicalContinuation<Rule> policy,
         Vec3 acceleration,
         physics_detail::PhysicsApplicationPermission permission,
         const IGroundStepAdmission* admission = nullptr) {
        GroundTerminalStepResult result;
        if (phase_ != GroundTerminalPhase::ready) {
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
        const auto captured = attempt.preview().linearSource();
        if (!captured) {
            result.certificate.failure = physics_detail::PhysicsContinuationFailure::replay;
            result.certificate.replay.failure =
                physics_detail::PhysicsBranchFailure::unsupportedSource;
            result.status = GroundTerminalStepStatus::certificateRejected;
            return result;
        }
        const auto& source = *captured;
        result.sourceVelocity = source.observation.velocity;
        result.certificate = physics_detail::certifyPhysicsContinuation(
            attempt.preview(),
            source.observation,
            acceleration,
            sequence_.size() - consumed_,
            sequence_.interval(),
            [&](std::size_t i) { return sequence_.at(consumed_ + i); },
            policy);
        if (!result.certificate.accepted()) {
            result.status = GroundTerminalStepStatus::certificateRejected;
            return result;
        }
        if (!admitGroundStep(admission,
                             {source.observation,
                              result.certificate.first.value().observation.position,
                              source.simulationTime,
                              sequence_.interval(),
                              GroundStepKind::sequence})) {
            result.status = GroundTerminalStepStatus::admissionRejected;
            return result;
        }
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

private:
    Sequence sequence_;
    std::size_t consumed_{};
    GroundTerminalPhase phase_{GroundTerminalPhase::refused};
    GroundTerminalStepStatus initial_{GroundTerminalStepStatus::unavailable};
    std::optional<physics_detail::PhysicsContinuationCertificate> initialCertificate_;
    std::optional<physics_detail::PhysicsSourceStamp> acknowledgedSource_;
};
} // namespace rgn::test_lab::test::ground
