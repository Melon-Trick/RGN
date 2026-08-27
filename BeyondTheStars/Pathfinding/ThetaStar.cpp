#include "SearchInternal.hpp"

namespace beyond_the_stars::pathfinding_detail {

PathResult runThetaStar(const SearchRequest& request) {
    SearchState state = initialize(request);
    QueueEntry entry;
    Record* current{};
    while (state.expanded < request.options.maximumExpandedNodes &&
           popNext(state, entry, current)) {
        closeAndTrack(request, state, entry, *current);
        if (state.reached) break;
        const float currentCost = current->g;
        const Int3 currentParent = current->parent;
        const bool currentHasParent = current->hasParent;

        for (const Int3 neighbour : request.volume.freeNeighbours(
                 entry.coordinate, request.options.connectivity, request.options.agentRadius)) {
            if (!diagonalStepVisible(request, state, entry.coordinate, neighbour)) continue;

            Int3 parent = entry.coordinate;
            float cost = currentCost + traversalCost(entry.coordinate, neighbour,
                                                      request.options, request.volume.voxelSize());
            if (currentHasParent && currentParent != entry.coordinate) {
                ++state.lineOfSightChecks;
                if (Raycaster::lineOfSight(request.volume,
                                            request.volume.voxelCenter(currentParent),
                                            request.volume.voxelCenter(neighbour),
                                            request.options.agentRadius)) {
                    const auto parentRecord = state.records.find(currentParent);
                    if (parentRecord != state.records.end()) {
                        const float parentCost = parentRecord->second.g +
                            traversalCost(currentParent, neighbour, request.options,
                                          request.volume.voxelSize());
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
