#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

namespace beyond_the_stars {
NavigationMotionSchedule
NavigationService::reservationTrajectory(NavigationAgentHandle handle,
                                         const MovementState& initial,
                                         const NavigationMotionScheduleSettings& settings) const {
    const auto* agent = implementation_ ? implementation_->resolve(handle) : nullptr;
    if (!agent || agent->observation.noLocomotion || agent->actionExecution || !agent->plan
        || agent->state != NavigationServiceState::followingPath || agent->plan->segmentCount() != 1
        || agent->plan->departure(0))
        return {};
    if (!implementation_->remainingRouteCurrent(*agent, agent->segmentIndex)) {
        NavigationMotionSchedule result;
        result.status = PathStatus::staleVolume;
        return result;
    }
    return buildMotionSchedule(agent->controller, initial, settings);
}

} // namespace beyond_the_stars
