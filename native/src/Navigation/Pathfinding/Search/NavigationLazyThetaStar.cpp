#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationLazyThetaStar.h>
#include <BeyondTheStars/Navigation/Volume/Volume.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/PathQueryEngine.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/HierarchyCorridor.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/PathReconstruction.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchCost.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/PostProcessing/NavigationPathPostProcessor.h>

#include <cmath>

namespace beyond_the_stars::pathfinding_detail {

PathResult runLazyThetaStar(const PreparedPathQuery& query) {
    SearchContext context = makeSearchContext(query);
    PendingSearchNode pending;
    SearchNodeRecord* current{};
    while (context.expandedNodes < query.options.search.maximumExpandedNodes &&
           takeNextNode(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options)) return *stop;
        if (current->hasParent && current->parent != pending.coordinate) {
            ++context.lineOfSightChecks;
            const auto direct = NavigationPathPostProcessor::evaluateSegment(
                query.volume, query.volume.voxelCenter(current->parent),
                query.volume.voxelCenter(pending.coordinate), query.options);
            if (!direct.valid) {
                float replacementCost = std::numeric_limits<float>::infinity();
                Int3 replacement{};
                for (const Int3 neighbour : query.volume.freeNeighbours(
                         pending.coordinate, query.options.search.connectivity,
                         query.options.traversal.agentRadius)) {
                    if (!withinHierarchyCorridor(query, neighbour)) continue;
                    const auto candidate = context.records.find(neighbour);
                    if (candidate == context.records.end() ||
                        !candidate->second.closed)
                        continue;
                    const auto replacementSegment =
                        NavigationPathPostProcessor::evaluateSegment(
                            query.volume,
                            query.volume.voxelCenter(neighbour),
                            query.volume.voxelCenter(pending.coordinate),
                            query.options);
                    if (!replacementSegment.valid) continue;
                    const float candidateCost = candidate->second.pathCost +
                                                replacementSegment.cost;
                    if (candidateCost < replacementCost) {
                        replacementCost = candidateCost;
                        replacement = neighbour;
                    }
                }
                if (!std::isfinite(replacementCost)) continue;
                current->pathCost = replacementCost;
                current->parent = replacement;
            } else {
                const auto parentRecord = context.records.find(current->parent);
                if (parentRecord != context.records.end())
                    current->pathCost =
                        parentRecord->second.pathCost + direct.cost;
            }
        }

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
                const auto parentRecord = context.records.find(currentParent);
                if (parentRecord != context.records.end()) {
                    const auto direct = NavigationPathPostProcessor::evaluateSegment(
                        query.volume,
                        query.volume.voxelCenter(currentParent),
                        query.volume.voxelCenter(neighbour), query.options);
                    if (direct.valid) {
                        cost = parentRecord->second.pathCost + direct.cost;
                        parent = currentParent;
                    }
                }
            }
            relaxSearchNode(query, context, neighbour, cost, parent);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume, {}, "volume changed during Lazy Theta* search"};
    }
    return buildSearchResult(query, std::move(context));
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {
PathResult NavigationLazyThetaStar::find(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, SearchAlgorithm::lazyThetaStar);
}
} // namespace beyond_the_stars
