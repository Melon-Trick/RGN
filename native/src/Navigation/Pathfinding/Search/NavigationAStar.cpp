#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchInternal.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationAStar.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationQueryFilter.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult runAStar(const SearchRequest& request) {
    SearchState state = initialize(request);
    QueueEntry entry;
    Record* current{};
    while (state.expanded < request.options.maximumExpandedNodes &&
           popNext(state, entry, current)) {
        if (const auto stop = interrupted(request.options)) return *stop;
        closeAndTrack(request, state, entry, *current);
        if (state.reached) break;
        const float currentCost = current->g;

        for (const Int3 neighbour : request.volume.freeNeighbours(
                 entry.coordinate, request.options.connectivity, request.options.agentRadius)) {
            if (!withinHierarchyCorridor(request, neighbour)) continue;
            if (request.options.queryFilter &&
                !request.options.queryFilter->allow(request.volume, entry.coordinate, neighbour))
                continue;
            if (!diagonalStepVisible(request, state, entry.coordinate, neighbour)) continue;
            const float cost = currentCost + traversalCost(request, entry.coordinate, neighbour);
            enqueue(request, state, neighbour, cost, entry.coordinate);
        }
        if (request.volume.revision() != request.revision)
            return {PathStatus::staleVolume, {}, "volume changed during A* search"};
    }
    return finalize(request, std::move(state));
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {
PathResult NavigationAStar::find(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) const {
    QueryOptions selected = options;
    selected.algorithm = SearchAlgorithm::aStar;
    return NavigationVolumePathfinder{}.find(volume, start, goal, selected);
}
} // namespace beyond_the_stars
