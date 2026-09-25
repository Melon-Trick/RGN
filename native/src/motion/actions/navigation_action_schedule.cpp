#include <beyond_the_stars/motion/actions/navigation_action_schedule.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/control/schedule_hold.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {
std::optional<NavigationActionStep> advanceActionTrajectory(
    const NavigationActionTrajectory& trajectory, float elapsedSeconds, float deltaTime) {
    const float duration = trajectory.duration();
    if (!std::isfinite(duration) || duration <= 0 || !std::isfinite(elapsedSeconds)
        || elapsedSeconds < 0 || elapsedSeconds > duration || !std::isfinite(deltaTime)
        || deltaTime <= 0)
        return {};
    const float next = std::min(duration, elapsedSeconds + deltaTime);
    if (next <= elapsedSeconds && elapsedSeconds != duration)
        return {};
    const auto state = trajectory.sample(next);
    return state && state->valid() ? std::optional{NavigationActionStep{*state, next}}
                                   : std::nullopt;
}
NavigationMotionSchedule buildActionSchedule(const NavigationActionTrajectory& trajectory,
                                             float elapsedSeconds,
                                             const NavigationMotionScheduleSettings& settings) {
    NavigationMotionSchedule result;
    const float duration = trajectory.duration();
    if (!settings.valid() || settings.braking || !std::isfinite(duration) || duration <= 0
        || !std::isfinite(elapsedSeconds) || elapsedSeconds < 0 || elapsedSeconds >= duration)
        return result;
    auto state = trajectory.sample(elapsedSeconds);
    if (!state || !state->valid())
        return result;
    std::vector<NavigationTimedPoint> points{
        {state->position + settings.centerOffset, settings.startSeconds}};
    if (!points.back().position.finite())
        return result;
    for (std::size_t i = 0; i < settings.maximumSteps; ++i) {
        // Accumulate in the same float clock as actual action playback, not i * dt.
        const auto next = advanceActionTrajectory(trajectory, elapsedSeconds, settings.timeStep);
        if (!next)
            return result;
        elapsedSeconds = next->elapsedSeconds;
        state = next->state;
        result.steps = i + 1;
        const double seconds =
            settings.startSeconds
            + static_cast<double>(result.steps) * static_cast<double>(settings.timeStep);
        if (!state || !state->valid() || !std::isfinite(seconds)
            || seconds <= points.back().seconds)
            return result;
        const auto position = state->position + settings.centerOffset;
        if (!position.finite())
            return result;
        points.push_back({position, seconds});
        if (elapsedSeconds == duration) {
            if (settings.goalHoldSeconds > 0
                && (state->velocity != Vec3{} || state->acceleration != Vec3{}))
                return result;
            if (!motion_detail::appendScheduleHold(points, settings.goalHoldSeconds))
                return result;
            result.status = PathStatus::success;
            result.terminal = *state;
            result.points = std::move(points);
            return result;
        }
    }
    result.status = PathStatus::budgetExceeded;
    return result;
}
} // namespace beyond_the_stars
