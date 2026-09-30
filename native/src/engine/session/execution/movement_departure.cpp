#include <beyond_the_stars/engine/session/execution/movement_step.h>
#include <beyond_the_stars/framework/memory/retained_memory_budget.h>

#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_domain_route.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
NavigationServiceOutput
NavigationService::Implementation::MovementStep::finishSegment(MovementCommand movement) {
    const auto* departure =
        step.target.plan ? step.target.plan->departure(step.target.segmentIndex) : nullptr;
    // A geometric endpoint is not yet a resting body. Keep the final controller alive
    // until its ordinary acceleration/jerk-limited stop completes; goal dwell must not
    // fabricate a zero-velocity observation or discard the final braking tick.
    if (!departure && !step.dynamics
        && (movement.desiredVelocity != Vec3{} || movement.desiredAcceleration != Vec3{})) {
        movement.reachedPathEnd = false;
        return step.finish(std::move(movement));
    }
    if (departure && step.target.controller.isBraking()) {
        movement.reachedPathEnd = false;
        return step.finish(std::move(movement));
    }
    step.target.controller.clear();
    if (!departure) {
        step.target.state = NavigationServiceState::succeeded;
        step.target.message = "destination reached";
        return step.finish(std::move(movement));
    }

    return beginTransition(*departure, std::move(movement));
}
NavigationServiceOutput NavigationService::Implementation::MovementStep::beginTransition(
    const TransitionTraversal& transition, MovementCommand movement) {
    if (!transition.action.valid() && !transition.providerLink) {
        if (transition.constraint.motion != NavigationTransitionMotion::unconstrained) {
            step.service.fail(step.target,
                              PathStatus::invalidRequest,
                              "constrained transition has no semantic action handler");
        } else if (!step.service.activateSegment(step.target, step.target.segmentIndex + 1)) {
            step.service.fail(
                step.target, PathStatus::invalidRequest, "next provider segment is not executable");
        }
        return step.dynamics ? step.finish(std::move(movement)) : step.finish();
    }

    if (!step.target.profile.supports(transition.action)) {
        step.service.fail(step.target,
                          PathStatus::invalidRequest,
                          "agent does not support the selected traversal action");
        return step.finish();
    }
    if ((step.target.reservationExecution || step.dynamics)
        && !step.service.actions.externallyDriven(transition)) {
        step.service.fail(step.target,
                          PathStatus::invalidRequest,
                          "reserved actions require externally proposed movement");
        return step.finish();
    }
    try {
        step.target.actionExecution =
            step.service.actions.begin(step.target.request, transition, step.state.position);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        step.service.fail(step.target,
                          PathStatus::budgetExceeded,
                          "action execution retained-payload budget exceeded");
        return step.finish();
    }
    if (!step.target.actionExecution) {
        step.service.fail(
            step.target, PathStatus::noPath, "no available handler for semantic transition");
        return step.finish();
    }
    step.target.state = NavigationServiceState::executingTransition;
    return step.dynamics ? step.finish(std::move(movement)) : step.finish();
}

} // namespace beyond_the_stars
