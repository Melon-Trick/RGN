#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationThetaStar.h>
#include <BeyondTheStars/Navigation/Volume/Volume.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/PathQueryEngine.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/HierarchyCorridor.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/PathReconstruction.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchCost.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/PostProcessing/NavigationPathPostProcessor.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult runThetaStar(const PreparedPathQuery& query) {
    SearchContext context = makeSearchContext(query);
    PendingSearchNode pending;
    SearchNodeRecord* current{};
    while (context.expandedNodes < query.options.search.maximumExpandedNodes &&
           takeNextNode(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options)) return *stop;
        closeSearchNode(query, context, pending, *current);
        if (context.reachedGoal) break;
        const float currentCost = current->pathCost;
        const Int3 currentParent = current->parent;
        const bool currentHasParent = current->hasParent;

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

            Int3 parent = pending.coordinate;
            float cost = currentCost + transitionCost(
                query, pending.coordinate, neighbour);
            if (currentHasParent && currentParent != pending.coordinate) {
                ++context.lineOfSightChecks;
                const auto direct = NavigationPathPostProcessor::evaluateSegment(
                    query.volume, query.volume.voxelCenter(currentParent),
                    query.volume.voxelCenter(neighbour), query.options);
                if (direct.valid) {
                    const auto parentRecord = context.records.find(currentParent);
                    if (parentRecord != context.records.end()) {
                        const float parentCost =
                            parentRecord->second.pathCost + direct.cost;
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

namespace beyond_the_stars {
PathResult NavigationThetaStar::find(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, SearchAlgorithm::thetaStar);
}
} // namespace beyond_the_stars
