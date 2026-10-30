#pragma once

#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/search/hierarchy_corridor.h>
#include <rgn/planning/search/navigation_query_filter.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/path_reconstruction.h>
#include <rgn/planning/search/search_context.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <string>
#include <string_view>
#include <utility>

namespace rgn::pathfinding_detail {

/// Common interruption, frontier, filtering and stale-world lifecycle for grid searches.
/// Strategy callbacks contain only the algorithm-specific parent/relaxation rules and compile
/// inline, avoiding both copy-pasted loops and virtual dispatch in the hot path.
template <typename PrepareCurrent, typename RelaxNeighbour>
PathResult runGridSearch(const PreparedPathQuery& query,
                         std::string_view algorithm,
                         PrepareCurrent&& prepareCurrent,
                         RelaxNeighbour&& relaxNeighbour) {
    SearchContext context = makeSearchContext(query);
    PendingSearchNode pending;
    SearchNodeRecord* current{};
    std::array<Int3, 26> neighbourStorage;
    while (context.expandedNodes < query.options.search.maximumExpandedNodes
           && takeNextNode(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options))
            return *stop;
        if (!prepareCurrent(context, pending, *current))
            continue;
        closeSearchNode(query, context, pending, *current);
        if (context.reachedGoal)
            break;

        const auto neighbours = query.volume.freeNeighbours(pending.coordinate,
                                                            neighbourStorage,
                                                            query.options.search.connectivity,
                                                            query.options.traversal.agentRadius);
        const GridNeighbourSupport support(pending.coordinate, neighbours);
        for (const Int3 neighbour : neighbours) {
            if (!withinHierarchyCorridor(query, neighbour))
                continue;
            if (query.options.policies.queryFilter
                && !query.options.policies.queryFilter->allow(
                    query.volume, pending.coordinate, neighbour))
                continue;
            if (!diagonalTransitionAllowed(query, context, pending.coordinate, neighbour, support))
                continue;
            relaxNeighbour(context, pending, *current, neighbour);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume,
                    {},
                    "volume changed during " + std::string(algorithm) + " search"};
    }
    return buildSearchResult(query, std::move(context));
}

} // namespace rgn::pathfinding_detail
