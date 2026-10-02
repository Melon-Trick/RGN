#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/navigation/providers/volume_routing_edges.h>
#include <rgn/navigation/providers/volume_routing_grid.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/search/navigation_query_filter.h> // IWYU pragma: keep
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_context.h>
#include <rgn/planning/search/search_cost.h>
#include <rgn/world/geometry/voxel_grid_geometry.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>
#include <rgn/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

namespace rgn::routing_detail {
PathStatus captureVolumeRoutingEdges(const pathfinding_detail::PreparedPathQuery& query,
                                     std::span<const NavigationConnectivityNode> nodes,
                                     std::span<const std::uint8_t> traversable,
                                     std::size_t maximumPortals,
                                     foundation_detail::BudgetVector<NavigationPortal>& portals) {
    using namespace pathfinding_detail;
    auto* memory = portals.get_allocator().resource();
    foundation_detail::BudgetVector<std::uint32_t> masks(memory);
    foundation_detail::BudgetVector<float> costs(memory);
    masks.resize(nodes.size());
    const VolumeRoutingGrid grid{query.volume.dimensions()};
    const auto directions = detail::voxelNeighbourDirections(query.options.search.connectivity);
    SearchContext context(memory);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (const auto stopped = queryInterruption(query.options))
            return stopped->status;
        const auto cell = grid.coordinate(nodes[i].id);
        for (std::size_t d = 0; d < directions.size(); ++d) {
            const auto next = cell + directions[d];
            if (!query.volume.contains(next) || !traversable[grid.identity(next) - 1])
                continue;
            if (query.options.policies.queryFilter
                && !query.options.policies.queryFilter->allow(query.volume, cell, next))
                continue;
            if (!diagonalTransitionAllowed(query, context, cell, next))
                continue;
            const auto cost = transitionCost(query, cell, next);
            if (!std::isfinite(cost) || cost < 0)
                continue;
            if (costs.size() == maximumPortals)
                return PathStatus::budgetExceeded;
            costs.push_back(cost);
            masks[i] |= std::uint32_t{1} << d;
        }
    }
    // No geometric growth of the much larger public portal records. Compact
    // masks/costs preserve accepted edges and callback order without a second query.
    portals.reserve(costs.size());
    std::size_t costIndex{};
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (const auto stopped = queryInterruption(query.options))
            return stopped->status;
        const auto cell = grid.coordinate(nodes[i].id);
        for (std::size_t d = 0; d < directions.size(); ++d) {
            if (!(masks[i] & (std::uint32_t{1} << d)))
                continue;
            const auto next = cell + directions[d];
            portals.push_back({nodes[i].id,
                               grid.identity(next),
                               query.volume.voxelCenter(cell),
                               query.volume.voxelCenter(next),
                               costs[costIndex++],
                               0});
        }
    }
    return PathStatus::success;
}
} // namespace rgn::routing_detail
