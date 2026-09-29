#pragma once
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/schedule_hold.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace beyond_the_stars::motion_detail {
struct DrivenScheduleFrame {
    NavigationDrivenMovement movement;
    bool complete{};
    PathStatus failure{PathStatus::noPath};
};
/// Shared full-state rollout. Step owns execution semantics; this owns clocks, quotas,
/// terminal rest, goal holding and all-or-nothing output publication.
template <class Step>
NavigationDrivenSchedule rolloutDriven(const NavigationDrivenState& observed,
                                       const NavigationMotionScheduleSettings& settings,
                                       Step&& advance,
                                       const QueryControl& execution = {}) {
    NavigationDrivenSchedule result;
    auto state = observed;
    std::vector<NavigationTimedPoint> points{
        {state.motion.state.transform.translation + settings.centerOffset, settings.startSeconds}};
    if (!points.back().position.finite())
        return result;
    for (std::size_t step = 0; step < settings.maximumSteps; ++step) {
        const auto interrupted = query_detail::interruptionStatus(execution);
        if (interrupted != PathStatus::success) {
            result.schedule.status = interrupted;
            return result;
        }
        const auto frame = advance(state);
        const auto& next = frame.movement;
        result.schedule.steps = step + 1;
        if (next.modelSteps > std::numeric_limits<std::size_t>::max() - result.modelSteps)
            return result;
        result.modelSteps += next.modelSteps;
        if (next.status != NavigationDrivenStatus::advanced
            && next.status != NavigationDrivenStatus::parked) {
            result.schedule.status = frame.failure;
            return result;
        }
        state = next.next;
        const double seconds =
            settings.startSeconds
            + static_cast<double>(result.schedule.steps) * static_cast<double>(settings.timeStep);
        const auto position = state.motion.state.transform.translation + settings.centerOffset;
        if (!state.valid() || !position.finite() || !std::isfinite(seconds)
            || seconds <= points.back().seconds)
            return result;
        points.push_back({position, seconds});
        if (frame.complete) {
            if (state.motion.state.linearVelocity != Vec3{}
                || state.motion.state.angularVelocity != Vec3{}
                || state.observedAcceleration != Vec3{}
                || !appendScheduleHold(points, settings.goalHoldSeconds))
                return result;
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
} // namespace beyond_the_stars::motion_detail
