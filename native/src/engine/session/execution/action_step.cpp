#include <beyond_the_stars/engine/session/execution/action_step.h>

#include <optional>
#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/actions/navigation_action_system.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
NavigationServiceOutput
NavigationService::Implementation::ActionStep::finish(MovementCommand command) const {
    auto result = service.output(handle, &target, std::move(command));
    result.driven = {};
    return result;
}
std::optional<NavigationServiceOutput> NavigationService::Implementation::ActionStep::advance() {
    if (!target.actionExecution || !target.plan || !target.plan->departure(target.segmentIndex)) {
        service.fail(
            target, PathStatus::invalidRequest, "transition execution state is inconsistent");
        return finish();
    }
    MovementCommand admitted;
    if (target.reservationExecution || proposal)
        if (auto result = admitProposal(admitted))
            return result;
    const NavigationActionStatus actionStatus =
        service.actions.update(*target.actionExecution, state.position, deltaTime, state.support);
    if (actionStatus == NavigationActionStatus::running)
        return finish(std::move(admitted));
    static_cast<void>(service.actions.release(*target.actionExecution));
    target.actionExecution.reset();
    if (actionStatus == NavigationActionStatus::interrupted)
        return interrupt(std::move(admitted));
    if (actionStatus != NavigationActionStatus::succeeded) {
        const bool timedOut = actionStatus == NavigationActionStatus::timedOut;
        // Preserve the execution failure: an expired physical action is not a missing route.
        service.fail(target,
                     timedOut ? PathStatus::timedOut : PathStatus::noPath,
                     actionStatus == NavigationActionStatus::invalidLanding
                         ? "action succeeded without required observed landing support"
                     : timedOut ? "semantic transition execution timed out"
                                : "semantic transition execution failed");
        return finish();
    }
    validateLanding();
    if (!dynamics && target.state == NavigationServiceState::followingPath && proposal
        && proposal->position == state.position && proposal->velocity == state.velocity
        && proposal->acceleration == state.acceleration)
        return finish(std::move(admitted));
    if (!dynamics || target.state != NavigationServiceState::followingPath)
        return finish();
    return std::nullopt;
}
} // namespace beyond_the_stars
