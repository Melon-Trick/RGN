#pragma once

#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/schedule/hold.h>
#include <rgn/planning/core/query_interruption.h>

#include <cmath>

namespace rgn::motion_detail {
/// The shared MovementController integrator. The caller owns the isolated controller and point
/// storage, including its allocator; failures leave private scratch for the caller to discard.
/// No result points are published here. Driven models retain their distinct full-state executor.
struct IgnoreMotionObservation {
    void operator()(const MovementState&, double) const noexcept {}
};
/// Optional synchronous sink observes complete physical states, including the initial
/// state. It must not retain references or reenter this controller. Allocation/limit
/// failures propagate to the owning transaction, which publishes no partial schedule.
template <class Points, class Observer = IgnoreMotionObservation>
NavigationMotionSchedule rolloutMotion(MovementController& controller,
                                       const MovementState& initial,
                                       const NavigationMotionScheduleSettings& settings,
                                       Points& points,
                                       const QueryControl& execution = {},
                                       Observer observe = {},
                                       const QueryControl* outerExecution = nullptr) {
    NavigationMotionSchedule result;
    controller.braking(settings.braking);
    auto state = initial;
    points.push_back({state.position + settings.centerOffset, settings.startSeconds});
    if (!points.back().position.finite())
        return result;
    observe(state, settings.startSeconds);
    for (std::size_t step = 0; step < settings.maximumSteps; ++step) {
        const auto interrupted = query_detail::interruptionStatus(execution);
        if (interrupted != PathStatus::success) {
            result.status = interrupted;
            return result;
        }
        if (outerExecution) {
            const auto outer = query_detail::interruptionStatus(*outerExecution);
            if (outer != PathStatus::success) {
                result.status = outer;
                return result;
            }
        }
        const auto command = controller.update(state, settings.timeStep);
        result.steps = step + 1;
        if (!command.valid) {
            result.status = PathStatus::noPath;
            return result;
        }
        applyCommand(state, command, settings.timeStep);
        const double seconds =
            settings.startSeconds
            + static_cast<double>(result.steps) * static_cast<double>(settings.timeStep);
        if (!state.valid() || !std::isfinite(seconds) || seconds <= points.back().seconds)
            return result;
        points.push_back({state.position + settings.centerOffset, seconds});
        if (!points.back().position.finite())
            return result;
        observe(state, seconds);
        if ((command.reachedPathEnd || settings.braking) && state.velocity == Vec3{}
            && state.acceleration == Vec3{}) {
            if (!appendScheduleHold(points, settings.goalHoldSeconds))
                return result;
            result.terminal = state;
            result.status = PathStatus::success;
            return result;
        }
    }
    result.status = PathStatus::budgetExceeded;
    return result;
}
} // namespace rgn::motion_detail
