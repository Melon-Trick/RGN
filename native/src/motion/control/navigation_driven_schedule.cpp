#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace beyond_the_stars {
NavigationDrivenSchedule buildDrivenSchedule(const MovementController& controller,
                                             const INavigationMotionModel& model,
                                             const NavigationDrivenSettings& dynamics,
                                             const NavigationDrivenState& observed,
                                             const NavigationMotionScheduleSettings& settings) {
    NavigationDrivenSchedule result;
    if (!settings.valid() || !dynamics.valid() || !dynamics.parkingEnabled || !observed.valid()
        || !model.valid())
        return result;
    auto snapshot = snapshotMotionController(controller);
    if (!snapshot)
        return result;
    snapshot->braking(settings.braking);
    auto state = observed;
    std::vector<NavigationTimedPoint> points{
        {state.motion.state.transform.translation + settings.centerOffset, settings.startSeconds}};
    if (!points.back().position.finite())
        return result;
    for (std::size_t step = 0; step < settings.maximumSteps; ++step) {
        const auto next = driveMovement(*snapshot, model, dynamics, state, settings.timeStep);
        result.schedule.steps = step + 1;
        if (next.modelSteps > std::numeric_limits<std::size_t>::max() - result.modelSteps)
            return result;
        result.modelSteps += next.modelSteps;
        if (next.status != NavigationDrivenStatus::advanced
            && next.status != NavigationDrivenStatus::parked) {
            result.schedule.status = PathStatus::noPath;
            return result;
        }
        state = next.next;
        const double seconds =
            settings.startSeconds
            + static_cast<double>(result.schedule.steps) * static_cast<double>(settings.timeStep);
        const auto position = state.motion.state.transform.translation + settings.centerOffset;
        if (!position.finite() || !std::isfinite(seconds) || seconds <= points.back().seconds)
            return result;
        points.push_back({position, seconds});
        if (next.status == NavigationDrivenStatus::parked) {
            const double end = seconds + settings.goalHoldSeconds;
            if (!std::isfinite(end) || end <= seconds)
                return result;
            points.push_back({position, end});
            result.schedule.points = std::move(points);
            result.schedule.terminal = state.movementState();
            result.schedule.status = PathStatus::success;
            result.terminal = state;
            return result;
        }
    }
    result.schedule.status = PathStatus::budgetExceeded;
    return result;
}
} // namespace beyond_the_stars
