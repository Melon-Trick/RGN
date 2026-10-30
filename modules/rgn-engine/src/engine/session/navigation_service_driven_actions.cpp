#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/driven_step_origin.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <optional>
#include <utility>

namespace rgn {
namespace {
struct DrivenActionPreparation {
    std::optional<NavigationDrivenActionPrediction> candidate;
    const char* rejection{};
};
// Pure full-body preparation: no service/controller/action-clock access. This
// retains the predictor's refusal/exception and host parking contracts before
// lifecycle admission. The caller owns publication and completion acknowledgement.
DrivenActionPreparation prepareActionBody(const NavigationPendingAction& pending,
                                          const NavigationDrivenForecast& observed,
                                          float deltaTime) {
    if (!observed.settings.actionPrediction)
        return {{}, "full-state action predictor required"};
    const auto predicted =
        observed.settings.actionPrediction(pending, observed.observed, deltaTime);
    if (!predicted || !predicted->state.valid())
        return {{}, "full-state action prediction refused or invalid"};
    if (predicted->interrupted) {
        auto terminal = observed;
        terminal.observed = predicted->state;
        if (predicted->complete || !pending.braking || !terminal.canHold())
            return {{}, "action interruption requires braking and an explicitly held resting body"};
    }
    return {predicted, {}};
}
} // namespace
NavigationServiceOutput
engine_detail::DrivenStepAccess::drive(NavigationService& service,
                                       NavigationAgentHandle agent,
                                       const NavigationDrivenForecast& observed,
                                       float deltaTime,
                                       std::optional<DrivenStepReceipt>& receipt) {
    return service.driveImpl(agent, observed, deltaTime, &receipt);
}
NavigationServiceOutput NavigationService::drive(NavigationAgentHandle agent,
                                                 const NavigationDrivenForecast& observed,
                                                 float deltaTime) {
    return driveImpl(agent, observed, deltaTime, nullptr);
}
NavigationServiceOutput
NavigationService::driveImpl(NavigationAgentHandle agent,
                             const NavigationDrivenForecast& observed,
                             float deltaTime,
                             std::optional<engine_detail::DrivenStepReceipt>* drivenReceipt) {
    if (drivenReceipt)
        drivenReceipt->reset();
    const auto pending = pendingAction(agent);
    if (!pending || !observed.valid() || !std::isfinite(deltaTime) || deltaTime <= 0)
        return updateImpl(
            agent, observed.observed.movementState(), deltaTime, &observed, nullptr, drivenReceipt);
    auto result = status(agent);
    result.movement = {};
    if (!implementation_->actions.acceptsExternalProposal(pending->execution.id, true))
        return result;
    // Capture the action owner's immutable source before admission/acknowledgement
    // can activate the next segment. No model work or completion flag identifies
    // that source. The receipt is published only with an applicable proposal.
    const auto actionPlan = drivenReceipt ? motionPlan(agent) : std::nullopt;
    const auto actionLeaf = actionPlan ? actionPlan->segment(pending->segmentIndex) : std::nullopt;
    const auto actionStamp = actionLeaf ? actionLeaf->constraintStamp() : std::nullopt;
    NavigationDrivenActionPrediction proposal{observed.observed, false, false};
    const bool predict =
        implementation_->actions.acceptsExternalProposal(pending->execution.id, false);
    auto origin = motion_detail::DrivenStepOrigin::observedActionAcknowledgement;
    if (predict) {
        const auto prepared = prepareActionBody(*pending, observed, deltaTime);
        if (!prepared.candidate) {
            result.pathStatus = PathStatus::invalidRequest;
            result.message = prepared.rejection;
            return result;
        }
        proposal = *prepared.candidate;
        origin = motion_detail::DrivenStepOrigin::actionPrediction;
    }
    const auto acknowledgement = proposal.state.movementState();
    if (!predict) {
        // Consume the fresh landing observation, then integrate the next model segment
        // during this tick. A queued acknowledgement is not a stationary physical step.
        result = updateImpl(
            agent, acknowledgement, deltaTime, &observed, &acknowledgement, drivenReceipt);
        if (result.driven || !result.movement.valid)
            return result;
    } else {
        result = updateAction(agent,
                              pending->execution.id,
                              pending->execution.request,
                              observed.observed.movementState(),
                              proposal.state.movementState(),
                              deltaTime);
    }
    if (!result.movement.valid || result.state == NavigationServiceState::failed)
        return result;
    if ((proposal.complete || proposal.interrupted)
        && result.state == NavigationServiceState::executingTransition
        && !implementation_->actions.completeExternal(pending->execution.id,
                                                      pending->execution.request,
                                                      proposal.interrupted
                                                          ? NavigationActionStatus::interrupted
                                                          : NavigationActionStatus::succeeded))
        return status(agent);
    const bool stopped = result.state == NavigationServiceState::cancelled && observed.canHold();
    result.driven = NavigationDrivenMovement{stopped ? NavigationDrivenStatus::parked
                                                     : NavigationDrivenStatus::advanced,
                                             std::move(proposal.state),
                                             result.movement,
                                             0};
    if (drivenReceipt)
        *drivenReceipt = engine_detail::DrivenStepReceipt{origin, actionStamp};
    return result;
}
} // namespace rgn
