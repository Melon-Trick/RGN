#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationAStar.h>
#include <BeyondTheStars/Navigation/Volume/Volume.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/PathQueryEngine.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/HierarchyCorridor.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/PathReconstruction.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchCost.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult runAStar(const PreparedPathQuery& query) {
    SearchContext context = makeSearchContext(query);
    PendingSearchNode pending;
    SearchNodeRecord* current{};
    while (context.expandedNodes < query.options.search.maximumExpandedNodes &&
           takeNextNode(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options)) return *stop;
        closeSearchNode(query, context, pending, *current);
        if (context.reachedGoal) break;
        const float currentCost = current->pathCost;

        for (const Int3 neighbour : query.volume.freeNeighbours(
                 pending.coordinate, query.options.search.connectivity,
                 query.options.traversal.agentRadius)) {
            if (!withinHierarchyCorridor(query, neighbour)) continue;
            if (query.options.policies.queryFilter &&
                !query.options.policies.queryFilter->allow(
                    query.volume, pending.coordinate, neighbour))
                continue;
            if (!diagonalTransitionAllowed(
                    query, context, pending.coordinate, neighbour))
                continue;
            const float cost = currentCost + transitionCost(
                query, pending.coordinate, neighbour);
            relaxSearchNode(
                query, context, neighbour, cost, pending.coordinate);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume, {}, "volume changed during A* search"};
    }
    return buildSearchResult(query, std::move(context));
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {
PathResult NavigationAStar::find(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, SearchAlgorithm::aStar);
}
} // namespace beyond_the_stars
