#include <beyond_the_stars/engine/session/execution/action_step.h>

#include <optional>
#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/actions/navigation_action_system.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
std::optional<NavigationServiceOutput> NavigationService::Implementation::ActionStep::advance() {
    if (!step.target.actionExecution || !step.target.plan
        || !step.target.plan->departure(step.target.segmentIndex)) {
        step.service.fail(
            step.target, PathStatus::invalidRequest, "transition execution state is inconsistent");
        return step.finish();
    }
    MovementCommand admitted;
    if (step.target.reservationExecution || proposal)
        if (auto result = admitProposal(admitted))
            return result;
    const NavigationActionStatus actionStatus = step.service.actions.update(
        *step.target.actionExecution, step.state.position, step.deltaTime, step.state.support);
    if (actionStatus == NavigationActionStatus::running)
        return step.finish(std::move(admitted));
    static_cast<void>(step.service.actions.release(*step.target.actionExecution));
    step.target.actionExecution.reset();
    if (actionStatus == NavigationActionStatus::interrupted)
        return interrupt(std::move(admitted));
    if (actionStatus != NavigationActionStatus::succeeded) {
        const bool timedOut = actionStatus == NavigationActionStatus::timedOut;
        // Preserve the execution failure: an expired physical action is not a missing route.
        step.service.fail(step.target,
                          timedOut ? PathStatus::timedOut : PathStatus::noPath,
                          actionStatus == NavigationActionStatus::invalidLanding
                              ? "action succeeded without required observed landing support"
                          : timedOut ? "semantic transition execution timed out"
                                     : "semantic transition execution failed");
        return step.finish();
    }
    validateLanding();
    if (!step.dynamics && step.target.state == NavigationServiceState::followingPath && proposal
        && proposal->position == step.state.position && proposal->velocity == step.state.velocity
        && proposal->acceleration == step.state.acceleration)
        return step.finish(std::move(admitted));
    if (!step.dynamics || step.target.state != NavigationServiceState::followingPath)
        return step.finish();
    return std::nullopt;
}
} // namespace beyond_the_stars
