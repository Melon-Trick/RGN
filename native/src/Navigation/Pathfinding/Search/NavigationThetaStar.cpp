#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchInternal.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationThetaStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>
#include <BeyondTheStars/Navigation/Pathfinding/Utils/NavigationPathPostProcessor.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult runThetaStar(const SearchRequest& request) {
    SearchState state = initialize(request);
    QueueEntry entry;
    Record* current{};
    while (state.expanded < request.options.maximumExpandedNodes &&
           popNext(state, entry, current)) {
        if (const auto stop = interrupted(request.options)) return *stop;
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
                ++state.lineOfSightChecks;
                const auto direct = NavigationPathPostProcessor::evaluateSegment(
                    request.volume, request.volume.voxelCenter(currentParent),
                    request.volume.voxelCenter(neighbour), request.options);
                if (direct.valid) {
                    const auto parentRecord = state.records.find(currentParent);
                    if (parentRecord != state.records.end()) {
                        const float parentCost =
                            parentRecord->second.g + direct.cost;
                        if (parentCost < cost) {
                            cost = parentCost;
                            parent = currentParent;
                        }
                    }
                }
            }
            enqueue(request, state, neighbour, cost, parent);
        }
        if (request.volume.revision() != request.revision)
            return {PathStatus::staleVolume, {}, "volume changed during Theta* search"};
    }
    return finalize(request, std::move(state));
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {
PathResult NavigationThetaStar::find(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    QueryOptions selected = options;
    selected.algorithm = SearchAlgorithm::thetaStar;
    return NavigationVolumePathfinder{}.find(volume, start, goal, selected);
}
} // namespace beyond_the_stars
