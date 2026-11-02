#include <rgn/engine/session/execution/movement_step.h>
#include <rgn/framework/memory/retained_memory_budget.h>

#include <utility>

#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_domain_route.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn {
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
    if (!departure) {
        completeDestination(step.target);
        return step.finish(std::move(movement));
    }
    step.target.controller.clear();
    return beginTransition(*departure, std::move(movement));
}
void NavigationService::Implementation::MovementStep::completeDestination(Agent& target) {
    DestinationCompletion completion{target};
    static_cast<void>(completion.publish());
}
NavigationService::Implementation::MovementStep::DestinationCompletion::DestinationCompletion(
    Agent& target)
    : target_(target), clear_(target.controller) {
    // Diagnostic text follows the shared best-effort contract. Prepare it while
    // the old state/controller remain coherent, including allocator inspection.
    Implementation::setDiagnostic(message_, "destination reached");
}
NavigationServiceOutput
NavigationService::Implementation::MovementStep::DestinationCompletion::prepareOutput(
    const Implementation& service, NavigationAgentHandle handle) const {
    auto result = service.output(handle, &target_);
    result.state = NavigationServiceState::succeeded;
    result.progress = clear_.progressAfterClear();
    result.replanRequired = false;
    Implementation::setDiagnostic(result.message, message_);
    return result;
}
bool NavigationService::Implementation::MovementStep::DestinationCompletion::publish() noexcept {
    if (!clear_.publish())
        return false;
    // Fixed scalar transition and one string swap: O(1) own time/space, no
    // allocation, source query, callback or payload destruction. Preparation,
    // diagnostic allocation and retirement reclamation have separate costs.
    target_.invalidateMovementCompletion();
    target_.state = NavigationServiceState::succeeded;
    target_.message.swap(message_);
    return true;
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

} // namespace rgn
