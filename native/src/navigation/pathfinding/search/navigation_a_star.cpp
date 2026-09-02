#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/search/hierarchy_corridor.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the query filter invoked below.
#include <beyond_the_stars/navigation/pathfinding/search/navigation_query_filter.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_reconstruction.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_context.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_cost.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <utility>

namespace beyond_the_stars::pathfinding_detail {

PathResult runAStar(const PreparedPathQuery& query) {
    SearchContext context = makeSearchContext(query);
    PendingSearchNode pending;
    SearchNodeRecord* current{};
    while (context.expandedNodes < query.options.search.maximumExpandedNodes
           && takeNextNode(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options))
            return *stop;
        closeSearchNode(query, context, pending, *current);
        if (context.reachedGoal)
            break;
        const float currentCost = current->pathCost;

        for (const Int3 neighbour :
             query.volume.freeNeighbours(pending.coordinate,
                                         query.options.search.connectivity,
                                         query.options.traversal.agentRadius)) {
            if (!withinHierarchyCorridor(query, neighbour))
                continue;
            if (query.options.policies.queryFilter
                && !query.options.policies.queryFilter->allow(
                    query.volume, pending.coordinate, neighbour))
                continue;
            if (!diagonalTransitionAllowed(query, context, pending.coordinate, neighbour))
                continue;
            const float cost = currentCost + transitionCost(query, pending.coordinate, neighbour);
            relaxSearchNode(query, context, neighbour, cost, pending.coordinate);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume, {}, "volume changed during A* search"};
    }
    return buildSearchResult(query, std::move(context));
}

} // namespace beyond_the_stars::pathfinding_detail
