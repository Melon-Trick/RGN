#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace beyond_the_stars {
bool NavigationMotionScheduleSettings::valid() const noexcept {
    return std::isfinite(startSeconds) && startSeconds >= 0 && std::isfinite(timeStep)
           && timeStep > 0 && maximumSteps > 0
           && maximumSteps <= std::numeric_limits<std::size_t>::max() - 2
           && std::isfinite(goalHoldSeconds) && goalHoldSeconds > 0 && centerOffset.finite();
}
NavigationMotionSchedule buildMotionSchedule(const MovementController& source,
                                             const MovementState& initial,
                                             const NavigationMotionScheduleSettings& settings) {
    NavigationMotionSchedule result;
    if (!settings.valid() || !initial.valid() || !source.valid())
        return result;
    const auto* plan = source.motionPlan();
    if (!plan || plan->segmentCount() != 1 || plan->departure(0))
        return result;
    MovementController controller(source.agent_, source.settings_);
    if (!controller.setMotionPlan(*plan))
        return result;
    controller.follower_ = source.follower_;
    controller.trajectoryCursor_ = source.trajectoryCursor_;
    controller.progressMonitor_ = source.progressMonitor_;
    controller.braking(settings.braking);
    auto state = initial;
    std::vector<NavigationTimedPoint> points;
    points.push_back({state.position + settings.centerOffset, settings.startSeconds});
    if (!points.back().position.finite())
        return result;
    for (std::size_t step = 0; step < settings.maximumSteps; ++step) {
        const auto command = controller.update(state, settings.timeStep);
        result.steps = step + 1;
        if (!command.valid) {
            result.status = PathStatus::noPath;
            return result;
        }
        state.position += command.desiredVelocity * settings.timeStep;
        state.velocity = command.desiredVelocity;
        state.acceleration = command.desiredAcceleration;
        state.forward = command.desiredForward;
        state.up = command.desiredUp;
        const double seconds =
            settings.startSeconds
            + static_cast<double>(result.steps) * static_cast<double>(settings.timeStep);
        if (!state.valid() || !std::isfinite(seconds) || seconds <= points.back().seconds)
            return result;
        points.push_back({state.position + settings.centerOffset, seconds});
        if (!points.back().position.finite())
            return result;
        if ((command.reachedPathEnd || settings.braking) && state.velocity == Vec3{}
            && state.acceleration == Vec3{}) {
            const double end = seconds + settings.goalHoldSeconds;
            if (!std::isfinite(end) || end <= seconds)
                return result;
            points.push_back({state.position + settings.centerOffset, end});
            result.points = std::move(points);
            result.terminal = state;
            result.status = PathStatus::success;
            return result;
        }
    }
    result.status = PathStatus::budgetExceeded;
    return result;
}
} // namespace beyond_the_stars
