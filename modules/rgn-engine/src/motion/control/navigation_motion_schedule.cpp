#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/schedule/motion_rollout.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <memory_resource>
#include <optional>
#include <utility>
#include <vector>

namespace rgn {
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
    // setMotionPlan already admitted this controller's immutable shared path and
    // cleared the standalone trajectory/owned follower path. Rebinding the same
    // plan here rescanned P points and recomputed a compensated suffix length,
    // only to overwrite that new follower with source.follower_ immediately.
    // Capture the admitted plan/state directly: shared geometry/curve/support,
    // independent cursors, progress, braking and owned identifier arrays.
    // Before: O(1+P+I) time, O(1+I) owned storage; after: O(1+I) time/storage; I
    // includes validation/copy of the agent's domain/action identifiers. Scalar
    // settings/tracker copies and shared-owner increments add O(1); the whole
    // snapshot is not O(1) when I grows. Initial path admission, physical rollout,
    // allocator costs and eventual last-owner destruction keep their own costs.
    // No terrain callback or source mutation is introduced by this copy.
    MovementController controller(source.agent_, source.settings_);
    controller.motionPlan_ = *plan;
    controller.finalDestination_ = source.finalDestination_;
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
    std::vector<NavigationTimedPoint> points;
    result = motion_detail::forecastMotionInto(source, initial, settings, points, execution);
    if (result.status == PathStatus::success)
        result.points = std::move(points);
    return result;
}
motion_detail::MotionForecast
motion_detail::buildMotionForecast(const MovementController& source,
                                   const MovementState& initial,
                                   const NavigationMotionScheduleSettings& settings,
                                   std::pmr::memory_resource* memory,
                                   const QueryControl& execution,
                                   MotionForecastLimit* limit) {
    if (limit)
        *limit = MotionForecastLimit::none;
    MotionForecast result(memory);
    result.metadata = forecastMotionInto(source, initial, settings, result.packed, execution);
    if (result.metadata.status != PathStatus::success)
        result.clear();
    // This integrator has exactly one budgetExceeded exit: exhausting its own
    // step loop. No foreign predictor or allocator failure is classified here.
    if (limit && result.metadata.status == PathStatus::budgetExceeded
        && result.metadata.steps == settings.maximumSteps)
        *limit = MotionForecastLimit::steps;
    return result;
}
} // namespace rgn
