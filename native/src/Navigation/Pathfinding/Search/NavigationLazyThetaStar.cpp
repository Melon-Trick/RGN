#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchInternal.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationLazyThetaStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>

#include <cmath>

namespace beyond_the_stars::pathfinding_detail {

PathResult runLazyThetaStar(const SearchRequest& request) {
    SearchState state = initialize(request);
    QueueEntry entry;
    Record* current{};
    while (state.expanded < request.options.maximumExpandedNodes &&
           popNext(state, entry, current)) {
        if (current->hasParent && current->parent != entry.coordinate) {
            ++state.lineOfSightChecks;
            if (!Raycaster::lineOfSight(request.volume,
                                        request.volume.voxelCenter(current->parent),
                                        request.volume.voxelCenter(entry.coordinate),
                                        request.options.agentRadius)) {
                float replacementCost = std::numeric_limits<float>::infinity();
                Int3 replacement{};
                for (const Int3 neighbour : request.volume.freeNeighbours(
                         entry.coordinate, request.options.connectivity,
                         request.options.agentRadius)) {
                    if (!withinHierarchyCorridor(request, neighbour)) continue;
                    const auto candidate = state.records.find(neighbour);
                    if (candidate == state.records.end() || !candidate->second.closed) continue;
                    const float candidateCost = candidate->second.g +
                        traversalCost(request, neighbour, entry.coordinate);
                    if (candidateCost < replacementCost) {
                        replacementCost = candidateCost;
                        replacement = neighbour;
                    }
                }
                if (!std::isfinite(replacementCost)) continue;
                current->g = replacementCost;
                current->parent = replacement;
            }
        }

        closeAndTrack(request, state, entry, *current);
        if (state.reached) break;
        const float currentCost = current->g;
        const Int3 currentParent = current->parent;
        const bool currentHasParent = current->hasParent;

        for (const Int3 neighbour : request.volume.freeNeighbours(
                 entry.coordinate, request.options.connectivity, request.options.agentRadius)) {
            if (!withinHierarchyCorridor(request, neighbour)) continue;
            if (request.options.queryFilter &&
                !request.options.queryFilter->allow(request.volume, entry.coordinate, neighbour))
                continue;
            if (!diagonalStepVisible(request, state, entry.coordinate, neighbour)) continue;

            Int3 parent = entry.coordinate;
            float cost = currentCost + traversalCost(request, entry.coordinate, neighbour);
            if (currentHasParent && currentParent != entry.coordinate) {
                const auto parentRecord = state.records.find(currentParent);
                if (parentRecord != state.records.end()) {
                    cost = parentRecord->second.g +
                           traversalCost(request, currentParent, neighbour);
                    parent = currentParent;
                }
            }
            enqueue(request, state, neighbour, cost, parent);
        }
        if (request.volume.revision() != request.revision)
            return {PathStatus::staleVolume, {}, "volume changed during Lazy Theta* search"};
    }
    return finalize(request, std::move(state));
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {
PathResult NavigationLazyThetaStar::find(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    QueryOptions selected = options;
    selected.algorithm = SearchAlgorithm::lazyThetaStar;
    return NavigationVolumePathfinder{}.find(volume, start, goal, selected);
}
} // namespace beyond_the_stars
