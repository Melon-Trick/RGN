#include <beyond_the_stars/navigation/foundation/navigation_types.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the injected observer interface invoked below.
#include <beyond_the_stars/navigation/pathfinding/core/navigation_query_observer.h>
#include <beyond_the_stars/navigation/pathfinding/search/kinematic_search_context.h>
#include <beyond_the_stars/navigation/pathfinding/search/kinematic_state.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_cost.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>

namespace beyond_the_stars::pathfinding_detail {

bool PendingKinematicStateOrder::operator()(const PendingKinematicState& lhs,
                                            const PendingKinematicState& rhs) const noexcept {
    if (lhs.estimatedTotalCost != rhs.estimatedTotalCost)
        return lhs.estimatedTotalCost > rhs.estimatedTotalCost;
    return lhs.pathCost < rhs.pathCost;
}

KinematicSearchContext makeKinematicSearchContext(const PreparedPathQuery& query) {
    KinematicSearchContext context;
    context.start = {query.start,
                     closestKinematicHeading(query.options.kinematic.initialDirection)};
    context.bestState = context.start;
    context.bestEstimatedCost = estimateCost(query, query.start, query.goal);
    KinematicSearchNodeRecord& start = context.records[context.start];
    start.pathCost = 0.0F;
    start.parent = context.start;
    start.hasParent = true;
    context.frontier.push(
        {context.bestEstimatedCost * query.options.search.heuristicWeight, 0.0F, context.start});
    return context;
}

bool takeNextKinematicState(KinematicSearchContext& context,
                            PendingKinematicState& pending,
                            KinematicSearchNodeRecord*& record) {
    while (!context.frontier.empty()) {
        pending = context.frontier.top();
        context.frontier.pop();
        const auto found = context.records.find(pending.state);
        if (found == context.records.end() || found->second.closed
            || pending.pathCost > found->second.pathCost + 1.0e-5F)
            continue;
        record = &found->second;
        return true;
    }
    return false;
}

void closeKinematicState(const PreparedPathQuery& query,
                         KinematicSearchContext& context,
                         const PendingKinematicState& pending,
                         KinematicSearchNodeRecord& record) {
    record.closed = true;
    ++context.expandedNodes;
    if (query.options.execution.observer)
        query.options.execution.observer->expanded(
            query.volume.id(), pending.state.coordinate, pending.pathCost);

    const float remaining = estimateCost(query, pending.state.coordinate, query.goal);
    if (remaining < context.bestEstimatedCost) {
        context.bestEstimatedCost = remaining;
        context.bestState = pending.state;
    }
    if (pending.state.coordinate != query.goal)
        return;

    const float goalAngle =
        std::acos(std::clamp(dot(directionForHeading(pending.state.heading),
                                 query.options.kinematic.goalDirection.normalized()),
                             -1.0F,
                             1.0F));
    if (!query.options.kinematic.requireGoalDirection
        || goalAngle <= query.options.kinematic.goalDirectionToleranceRadians) {
        context.bestState = pending.state;
        context.reachedGoal = true;
    }
}

void relaxKinematicState(const PreparedPathQuery& query,
                         KinematicSearchContext& context,
                         const KinematicState& state,
                         float pathCost,
                         const KinematicState& parent) {
    if (!std::isfinite(pathCost) || pathCost < 0.0F)
        return;
    KinematicSearchNodeRecord& next = context.records[state];
    if (next.closed || pathCost + 1.0e-5F >= next.pathCost)
        return;

    next.pathCost = pathCost;
    next.parent = parent;
    next.hasParent = true;
    const float estimatedRemaining = estimateCost(query, state.coordinate, query.goal);
    if (!std::isfinite(estimatedRemaining))
        return;
    context.frontier.push(
        {pathCost + query.options.search.heuristicWeight * estimatedRemaining, pathCost, state});
}

} // namespace beyond_the_stars::pathfinding_detail
