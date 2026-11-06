// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/waypoint_cursor.h>
#include <rgn/navigation/execution.h>
#include <cmath>

namespace rgn {
WaypointCursor::WaypointCursor(WaypointRoute route,
                               WaypointSettings settings,
                               MovementBody body) noexcept
    : route_(route), settings_(settings), body_(body) {}

WaypointTargetResult WaypointCursor::target(WaypointRouteRevision current) const noexcept {
    if (current != route_.revision)
        return {WaypointStatus::staleRoute, {}};
    if ((settings_.order != WaypointOrder::loop && settings_.order != WaypointOrder::pingPong)
        || !std::isfinite(settings_.positionTolerance) || settings_.positionTolerance < 0
        || !std::isfinite(settings_.speedTolerance) || settings_.speedTolerance < 0 || !body_.value)
        return {WaypointStatus::invalidSettings, {}};
    // O(1) work and retained state per agent, independent of the number of
    // points. The shared immutable list stays with its owner. Each point is
    // checked when addressed, including a malformed point later in the route.
    if (!current.route.identity || !current.world.identity || route_.points.empty()
        || !route_.points[index_].finite())
        return {WaypointStatus::invalidRoute, {}};
    return {holding_ ? WaypointStatus::holding : WaypointStatus::ready,
            WaypointTarget{index_, route_.points[index_]}};
}

WaypointStatus WaypointCursor::bind(WaypointRouteRevision current,
                                    const MovementExecution& execution) noexcept {
    if (const auto status = target(current).status; status != WaypointStatus::ready)
        return status;
    if (leg_)
        return WaypointStatus::awaitingLeg;
    const auto report = execution.report();
    const auto grant = execution.executionRevision();
    if (!grant.identity || report.phase != ExecutionPhase::ready
        || report.authority != ExecutionAuthority::notOwned)
        return WaypointStatus::wrongExecution;
    leg_ = grant;
    return WaypointStatus::bound;
}

WaypointStatus WaypointCursor::settle(WaypointRouteRevision current,
                                      const MovementExecution& execution) noexcept {
    const auto next = target(current);
    if (next.status != WaypointStatus::ready)
        return next.status;
    if (leg_ != execution.executionRevision())
        return WaypointStatus::wrongExecution;
    const auto report = execution.report();
    if (report.authority != ExecutionAuthority::notOwned
        || (report.phase != ExecutionPhase::completed && report.phase != ExecutionPhase::interrupted
            && report.phase != ExecutionPhase::failed))
        return WaypointStatus::awaitingLeg;
    leg_.reset();
    const auto arrival = execution.arrival();
    if (!arrival)
        return WaypointStatus::legFailed;
    if (arrival->body.value != body_.value || arrival->source != current.world || arrival->owner)
        return WaypointStatus::staleObservation;
    if (!arrival->state.position.finite() || !arrival->state.velocity.finite()
        || (arrival->state.position - next.target->position).length() > settings_.positionTolerance
        || arrival->state.velocity.length() > settings_.speedTolerance)
        return WaypointStatus::notReached;

    const auto last = route_.points.size() - 1;
    if (last == 0) {
        holding_ = true;
        return WaypointStatus::holding;
    }
    if (settings_.order == WaypointOrder::loop)
        index_ = index_ == last ? 0 : index_ + 1;
    else {
        if (index_ == 0 || index_ == last)
            backward_ = index_ == last;
        index_ = backward_ ? index_ - 1 : index_ + 1;
    }
    return WaypointStatus::advanced;
}
} // namespace rgn
