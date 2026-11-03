#include <rgn/framework/execution/relative_deadline.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/reserved_movement_continuation.h>
#include <rgn/planning/core/query_options.h>

#include <chrono>
#include <exception>
#include <memory>

#include <rgn_editor/avoidance_intents.h>
#include <rgn_editor/coordination/reservations/actor_continuation.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>

namespace rgn_editor {
using namespace rgn;
ActorContinuationAudit Runner::reservedExecutionAudit() const noexcept {
    return reservedActorContinuation_ ? reservedActorContinuation_->audit()
                                      : reservedExecutionFailure_;
}
void Runner::revokeReservedExecution() noexcept {
    if (reservedActorContinuation_)
        reservedActorContinuation_->revoke();
}
bool Runner::admitReservedExecution(const Document& document) {
    const auto& policy = document.reservedExecution;
    const auto refused = [&](MovementContinuationStatus status, const char* reason) {
        reservedExecutionFailure_.execution.status = status;
        message = reason;
        return false;
    };
    if (!policy.valid())
        return refused(MovementContinuationStatus::invalidRequest,
                       "Duree de continuation reservee invalide");
    if (!policy.enabled)
        return true;
    if (!document.reservationsEnabled || (document.formation.enabled && document.formation.moving)
        || document.trafficEnabled || document.groupTraffic.enabled
        || document.reservationAutomaticRecovery || document.arrivalPlacement.allowRestedRetarget
        || document.arrivalPlacement.allowStationaryGuidance
        || document.avoidanceIntents.mode != AvoidanceIntentMode::reactiveOnly)
        return refused(MovementContinuationStatus::unsupportedCapability,
                       "Execution reservee exacte : reservations requises, sans recalage, "
                       "trafic, intentions cooperatives ni formation mobile");
    return true;
}
bool Runner::prepareReservedExecution(const Document& document) {
    reservedActorContinuation_.reset();
    const auto& policy = document.reservedExecution;
    if (!policy.enabled)
        return true;
    const auto refused = [&](MovementContinuationStatus status, const char* reason) {
        reservedExecutionFailure_.execution.status = status;
        message = reason;
        return false;
    };
    QueryControl control;
    if (policy.maximumWorkspaceBytes)
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(policy.maximumWorkspaceBytes);
    if (policy.maximumSeconds > 0) {
        const auto deadline = execution_detail::relativeDeadline(policy.maximumSeconds,
                                                                 std::chrono::steady_clock::now());
        if (!deadline)
            return refused(MovementContinuationStatus::invalidRequest,
                           "Echeance de continuation non representable");
        control.deadline = *deadline;
    }
    const auto captured =
        captureReservedActorContinuation(actors_,
                                         document.actors,
                                         reservations_,
                                         timeStep,
                                         document.reservationRecovery.goalHoldSeconds,
                                         document.reservationRecovery.trackingMargin,
                                         control);
    if (!captured.value)
        return refused(captured.status,
                       "Capture de continuation refusee : acteurs simples reserves requis "
                       "et budget suffisant");
    reservedActorContinuation_ = captured.value;
    return true;
}
bool Runner::stepReservedExecution(const Document& document,
                                   std::chrono::steady_clock::time_point started) {
    const auto refused = [&](const char* reason) {
        revokeReservedExecution();
        halted_ = true;
        message = reason;
        report_.stopped = true;
        report_.error = reason;
        return false;
    };
    if (reservationRecoveryRequested_)
        return refused("Continuation reservee : recalage non pris en charge, reset necessaire");
    const auto result = reservedActorContinuation_->advance(actors_, seconds);
    if (result.status != MovementContinuationStatus::success)
        return refused("Continuation reservee refusee : reset necessaire");
    const auto indices = reservedActorContinuation_->actorIndices();
    if (!applyActorFrame(document, started))
        return refused("Publication de continuation refusee : reset necessaire");
    // Physical publication succeeded for the complete frame. Acknowledge before
    // reading progress/terminal policy; never execute the source controllers too.
    reservedActorContinuation_->applied(actors_);
    seconds = result.nextSeconds;
    bool accepted = true;
    std::exception_ptr terminalFailure;
    try {
        for (const auto index : indices) {
            auto& actor = actors_[index];
            if (actor.arrived || actor.targets.empty())
                continue;
            if (!acceptActorCommand(index, document.actors[index], actor.movement)) {
                accepted = false;
                break;
            }
        }
    } catch (...) {
        terminalFailure = std::current_exception();
    }
    // Terminal-policy failure cannot erase an already applied physical frame.
    // Record its exact native clock and observations, then halt/revoke as needed.
    recordActorFrame(document, started, result.nextSeconds);
    if (terminalFailure)
        std::rethrow_exception(terminalFailure);
    if (!accepted)
        return refused("Terminaison de continuation refusee : reset necessaire");
    return true;
}
} // namespace rgn_editor
