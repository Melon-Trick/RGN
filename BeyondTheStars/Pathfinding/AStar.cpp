#include "SearchInternal.hpp"

namespace beyond_the_stars::pathfinding_detail {

PathResult runAStar(const SearchRequest& request) {
    SearchState state = initialize(request);
    QueueEntry entry;
    Record* current{};
    while (state.expanded < request.options.maximumExpandedNodes &&
           popNext(state, entry, current)) {
        closeAndTrack(request, state, entry, *current);
        if (state.reached) break;
        const float currentCost = current->g;

        for (const Int3 neighbour : request.volume.freeNeighbours(
                 entry.coordinate, request.options.connectivity, request.options.agentRadius)) {
            if (!diagonalStepVisible(request, state, entry.coordinate, neighbour)) continue;
            const float cost = currentCost + traversalCost(entry.coordinate, neighbour,
                                                            request.options, request.volume.voxelSize());
            enqueue(request, state, neighbour, cost, entry.coordinate);
        }
        if (request.volume.revision() != request.revision)
            return {PathStatus::staleVolume, {}, "volume changed during A* search"};
    }
    return finalize(request, std::move(state));
}

} // namespace beyond_the_stars::pathfinding_detail
