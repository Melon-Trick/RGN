#pragma once

#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/reservation/forecast.h>
#include <rgn/motion/control/schedule/hold.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>
#include <rgn/planning/core/query_interruption.h>

#include <cmath>

namespace rgn::motion_detail {
/// The shared MovementController integrator. The caller owns the isolated controller and point
/// storage, including its allocator; failures leave private scratch for the caller to discard.
/// No result points are published here. Driven models retain their distinct full-state executor.
struct IgnoreMotionObservation {
    void operator()(const MovementState&, double) const noexcept {}
};
/// Synchronous step admission immediately before a controller command attempt,
/// including invalid/throwing commands. No input is retained or reentered.
struct IgnoreMotionStep {
    void operator()() const noexcept {}
};
/// Optional synchronous sink observes complete physical states, including the initial
/// state. It must not retain references or reenter this controller. Allocation/limit
/// failures propagate to the owning transaction, which publishes no partial schedule.
template <class Points,
          class Observer = IgnoreMotionObservation,
          class BeforeStep = IgnoreMotionStep>
NavigationMotionSchedule rolloutMotion(MovementController& controller,
                                       const MovementState& initial,
                                       const NavigationMotionScheduleSettings& settings,
                                       Points& points,
                                       const QueryControl& execution = {},
                                       Observer observe = {},
                                       const QueryControl* outerExecution = nullptr,
                                       BeforeStep beforeStep = {}) {
    NavigationMotionSchedule result;
    controller.braking(settings.braking);
    TrackingPreviewWorkspace tracking(controller, settings.timeStep);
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
        beforeStep();
        const auto command = tracking.update(state);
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
/// Same capture/admission for raw public schedules and private owned forecasts.
/// The output sink owns allocation and primitive storage; the integrator above
/// alone owns physical steps, observations, rounded clocks and hold semantics.
template <class Points>
NavigationMotionSchedule forecastMotionInto(const MovementController& source,
                                            const MovementState& initial,
                                            const NavigationMotionScheduleSettings& settings,
                                            Points& points,
                                            const QueryControl& execution) {
    if (!settings.valid() || !initial.valid() || !source.valid())
        return {};
    auto snapshot = snapshotMotionController(source);
    if (!snapshot)
        return {};
    return rolloutMotion(*snapshot, initial, settings, points, execution);
}
[[nodiscard]] MotionForecast buildMotionForecast(const MovementController& source,
                                                 const MovementState& initial,
                                                 const NavigationMotionScheduleSettings& settings,
                                                 std::pmr::memory_resource* memory,
                                                 const QueryControl& execution,
                                                 MotionForecastLimit* limit = nullptr);
} // namespace rgn::motion_detail
