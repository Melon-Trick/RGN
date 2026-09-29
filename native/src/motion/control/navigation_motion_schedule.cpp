#include <beyond_the_stars/motion/control/motion_schedule_rollout.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {
bool NavigationMotionScheduleSettings::valid() const noexcept {
    return std::isfinite(startSeconds) && startSeconds >= 0 && std::isfinite(timeStep)
           && timeStep > 0 && maximumSteps > 0
           && maximumSteps <= std::numeric_limits<std::size_t>::max() - 2
           && std::isfinite(goalHoldSeconds) && goalHoldSeconds >= 0 && centerOffset.finite();
}
std::optional<MovementController> snapshotMotionController(const MovementController& source) {
    const auto* plan = source.motionPlan();
    if (!source.valid() || !plan || plan->segmentCount() != 1 || plan->departure(0))
        return std::nullopt;
    MovementController controller(source.agent_, source.settings_);
    if (!controller.setMotionPlan(*plan, source.finalDestination_))
        return std::nullopt;
    controller.follower_ = source.follower_;
    controller.trajectoryCursor_ = source.trajectoryCursor_;
    controller.progressMonitor_ = source.progressMonitor_;
    controller.trajectoryTracker_ = source.trajectoryTracker_;
    controller.braking_ = source.braking_;
    return controller;
}
NavigationMotionSchedule buildMotionSchedule(const MovementController& source,
                                             const MovementState& initial,
                                             const NavigationMotionScheduleSettings& settings) {
    return buildMotionSchedule(source, initial, settings, {});
}
NavigationMotionSchedule buildMotionSchedule(const MovementController& source,
                                             const MovementState& initial,
                                             const NavigationMotionScheduleSettings& settings,
                                             const QueryControl& execution) {
    NavigationMotionSchedule result;
    if (!settings.valid() || !initial.valid() || !source.valid())
        return result;
    auto snapshot = snapshotMotionController(source);
    if (!snapshot)
        return result;
    std::vector<NavigationTimedPoint> points;
    result = motion_detail::rolloutMotion(*snapshot, initial, settings, points, execution);
    if (result.status == PathStatus::success)
        result.points = std::move(points);
    return result;
}
} // namespace beyond_the_stars
