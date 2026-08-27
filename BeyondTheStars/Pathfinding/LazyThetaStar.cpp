#include "SearchInternal.hpp"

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
                    const auto candidate = state.records.find(neighbour);
                    if (candidate == state.records.end() || !candidate->second.closed) continue;
                    const float candidateCost = candidate->second.g +
                        traversalCost(neighbour, entry.coordinate, request.options,
                                      request.volume.voxelSize());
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
            if (!diagonalStepVisible(request, state, entry.coordinate, neighbour)) continue;

            Int3 parent = entry.coordinate;
            float cost = currentCost + traversalCost(entry.coordinate, neighbour,
                                                      request.options, request.volume.voxelSize());
            if (currentHasParent && currentParent != entry.coordinate) {
                const auto parentRecord = state.records.find(currentParent);
                if (parentRecord != state.records.end()) {
                    cost = parentRecord->second.g +
                           traversalCost(currentParent, neighbour, request.options,
                                         request.volume.voxelSize());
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
