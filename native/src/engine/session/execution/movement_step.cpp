#include <beyond_the_stars/engine/session/execution/movement_step.h>

#include <utility>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"

namespace beyond_the_stars {
NavigationServiceOutput NavigationService::Implementation::MovementStep::advance() {
    if (step.target.state != NavigationServiceState::followingPath || !admitRoute())
        return step.finish();
    auto movement = computeMovement();
    if (!movement.valid) {
        rejectMovement();
        return step.finish();
    }
    if (!movement.reachedPathEnd)
        return step.finish(std::move(movement));
    return finishSegment(std::move(movement));
}
bool NavigationService::Implementation::MovementStep::admitRoute() {
    if (step.target.observation.noLocomotion || step.target.observation.replanOnDeviation) {
        if (!step.service.routeCurrent(step.target.route)) {
            step.service.fail(
                step.target, PathStatus::staleVolume, "observed route publication changed");
            return false;
        }
        step.service.observe(step.target, step.state.position, step.deltaTime);
        if (step.target.observation.noLocomotion || step.target.replanRequired)
            return false;
    }
    if (!step.service.remainingRouteCurrent(step.target, step.target.segmentIndex)) {
        step.service.fail(step.target,
                          PathStatus::staleVolume,
                          "active motion plan provider or transition publication changed");
        return false;
    }

    return true;
}

} // namespace beyond_the_stars
