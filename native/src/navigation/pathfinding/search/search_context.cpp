// NOLINTNEXTLINE(misc-include-cleaner): completes the injected observer interface invoked below.
#include <beyond_the_stars/navigation/pathfinding/core/navigation_query_observer.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the query filter invoked below.
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_context.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_cost.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace beyond_the_stars::pathfinding_detail {

bool PendingSearchNodeOrder::operator()(const PendingSearchNode& lhs,
                                        const PendingSearchNode& rhs) const noexcept {
    if (lhs.estimatedTotalCost != rhs.estimatedTotalCost)
        return lhs.estimatedTotalCost > rhs.estimatedTotalCost;
    return lhs.pathCost < rhs.pathCost;
}

SearchContext makeSearchContext(const PreparedPathQuery& query) {
    SearchContext context;
    context.bestCoordinate = query.start;
    context.bestEstimatedCost = estimateCost(query, query.start, query.goal);
    SearchNodeRecord& start = context.records[query.start];
    start.pathCost = 0.0F;
    start.parent = query.start;
    start.hasParent = true;
    context.frontier.push(
        {context.bestEstimatedCost * query.options.search.heuristicWeight, 0.0F, query.start});
    return context;
}

bool takeNextNode(SearchContext& context, PendingSearchNode& pending, SearchNodeRecord*& record) {
    while (!context.frontier.empty()) {
        pending = context.frontier.top();
        context.frontier.pop();
        const auto found = context.records.find(pending.coordinate);
        if (found == context.records.end() || found->second.closed
            || pending.pathCost > found->second.pathCost + 1.0e-5F)
            continue;
        record = &found->second;
        return true;
    }
    return false;
}

void closeSearchNode(const PreparedPathQuery& query,
                     SearchContext& context,
                     const PendingSearchNode& pending,
                     SearchNodeRecord& record) {
    record.closed = true;
    ++context.expandedNodes;
    if (query.options.execution.observer)
        query.options.execution.observer->expanded(
            query.volume.id(), pending.coordinate, pending.pathCost);

    const float remaining = estimateCost(query, pending.coordinate, query.goal);
    if (remaining < context.bestEstimatedCost) {
        context.bestEstimatedCost = remaining;
        context.bestCoordinate = pending.coordinate;
    }
    if (pending.coordinate == query.goal) {
        context.reachedGoal = true;
        context.bestCoordinate = pending.coordinate;
    }
}

bool diagonalTransitionAllowed(const PreparedPathQuery& query,
                               SearchContext& context,
                               Int3 from,
                               Int3 to) {
    const Int3 offset = to - from;
    const int changedAxes = (offset.x != 0) + (offset.y != 0) + (offset.z != 0);
    if (changedAxes <= 1)
        return true;

    ++context.lineOfSightChecks;
    const Int3 components[3]{{offset.x, 0, 0}, {0, offset.y, 0}, {0, 0, offset.z}};
    for (std::uint32_t mask = 1; mask < 7; ++mask) {
        Int3 intermediate = from;
        for (std::size_t axis = 0; axis < 3; ++axis)
            if ((mask & (1U << axis)) != 0)
                intermediate = intermediate + components[axis];
        if (intermediate == from || intermediate == to)
            continue;
        if (!query.volume.contains(intermediate)
            || !query.volume.traversable(intermediate, query.options.traversal.agentRadius))
            return false;
        if (query.options.policies.queryFilter
            && (!query.options.policies.queryFilter->allow(query.volume, from, intermediate)
                || !query.options.policies.queryFilter->allow(query.volume, intermediate, to)))
            return false;
    }
    return true;
}

void relaxSearchNode(const PreparedPathQuery& query,
                     SearchContext& context,
                     Int3 coordinate,
                     float pathCost,
                     Int3 parent) {
    if (!std::isfinite(pathCost) || pathCost < 0.0F)
        return;
    SearchNodeRecord& next = context.records[coordinate];
    if (next.closed || pathCost + 1.0e-5F >= next.pathCost)
        return;

    next.pathCost = pathCost;
    next.parent = parent;
    next.hasParent = true;
    const float estimatedRemaining = estimateCost(query, coordinate, query.goal);
    if (!std::isfinite(estimatedRemaining))
        return;
    context.frontier.push({pathCost + query.options.search.heuristicWeight * estimatedRemaining,
                           pathCost,
                           coordinate});
}

} // namespace beyond_the_stars::pathfinding_detail
