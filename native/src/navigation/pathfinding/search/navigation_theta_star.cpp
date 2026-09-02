#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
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

PathResult runThetaStar(const PreparedPathQuery& query) {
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
        const Int3 currentParent = current->parent;
        const bool currentHasParent = current->hasParent;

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

            Int3 parent = pending.coordinate;
            float cost = currentCost + transitionCost(query, pending.coordinate, neighbour);
            if (currentHasParent && currentParent != pending.coordinate) {
                ++context.lineOfSightChecks;
                const auto direct = NavigationPathPostProcessor::evaluateSegment(
                    query.volume,
                    query.volume.voxelCenter(currentParent),
                    query.volume.voxelCenter(neighbour),
                    query.options);
                if (direct.valid) {
                    const auto parentRecord = context.records.find(currentParent);
                    if (parentRecord != context.records.end()) {
                        const float parentCost = parentRecord->second.pathCost + direct.cost;
                        if (parentCost < cost) {
                            cost = parentCost;
                            parent = currentParent;
                        }
                    }
                }
            }
            relaxSearchNode(query, context, neighbour, cost, parent);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume, {}, "volume changed during Theta* search"};
    }
    return buildSearchResult(query, std::move(context));
}

} // namespace beyond_the_stars::pathfinding_detail
