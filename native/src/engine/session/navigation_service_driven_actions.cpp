#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <utility>

namespace beyond_the_stars {
NavigationServiceOutput NavigationService::drive(NavigationAgentHandle agent,
                                                 const NavigationDrivenForecast& observed,
                                                 float deltaTime) {
    const auto pending = pendingAction(agent);
    if (!pending || !observed.valid() || !std::isfinite(deltaTime) || deltaTime <= 0)
        return updateImpl(agent, observed.observed.movementState(), deltaTime, &observed);
    auto result = status(agent);
    result.movement = {};
    if (!implementation_->actions.acceptsExternalProposal(pending->execution.id, true))
        return result;
    NavigationDrivenActionPrediction proposal{observed.observed, false, false};
    const bool predict =
        implementation_->actions.acceptsExternalProposal(pending->execution.id, false);
    if (predict) {
        if (!observed.settings.actionPrediction) {
            result.pathStatus = PathStatus::invalidRequest;
            result.message = "full-state action predictor required";
            return result;
        }
        const auto predicted =
            observed.settings.actionPrediction(*pending, observed.observed, deltaTime);
        if (!predicted || !predicted->state.valid()) {
            result.pathStatus = PathStatus::invalidRequest;
            result.message = "full-state action prediction refused or invalid";
            return result;
        }
        if (predicted->interrupted) {
            auto terminal = observed;
            terminal.observed = predicted->state;
            if (predicted->complete || !pending->braking || !terminal.canHold()) {
                result.pathStatus = PathStatus::invalidRequest;
                result.message =
                    "action interruption requires braking and an explicitly held resting body";
                return result;
            }
        }
        proposal = *predicted;
    }
    const auto acknowledgement = proposal.state.movementState();
    if (!predict) {
        // Consume the fresh landing observation, then integrate the next model segment
        // during this tick. A queued acknowledgement is not a stationary physical step.
        result = updateImpl(agent, acknowledgement, deltaTime, &observed, &acknowledgement);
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
    return result;
}
} // namespace beyond_the_stars
