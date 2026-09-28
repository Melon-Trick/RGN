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
    NavigationDrivenActionPrediction proposal{observed.observed, false};
    if (implementation_->actions.acceptsExternalProposal(pending->execution.id, false)) {
        if (!observed.settings.actionPrediction) {
            result.pathStatus = PathStatus::invalidRequest;
            result.message = "full-state action predictor required";
            return result;
        }
        const auto predicted =
            observed.settings.actionPrediction(*pending, observed.observed, deltaTime);
        if (!predicted || !predicted->state.valid())
            return result;
        proposal = *predicted;
    }
    result = updateAction(agent,
                          pending->execution.id,
                          pending->execution.request,
                          observed.observed.movementState(),
                          proposal.state.movementState(),
                          deltaTime);
    if (!result.movement.valid || result.state == NavigationServiceState::failed)
        return result;
    if (proposal.complete && result.state == NavigationServiceState::executingTransition
        && !completeAction(agent,
                           pending->execution.id,
                           pending->execution.request,
                           NavigationActionStatus::succeeded))
        return status(agent);
    result.driven = NavigationDrivenMovement{
        NavigationDrivenStatus::advanced, std::move(proposal.state), result.movement, 0};
    return result;
}
} // namespace beyond_the_stars
