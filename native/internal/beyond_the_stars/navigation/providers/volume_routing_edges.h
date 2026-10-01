#pragma once
#include <beyond_the_stars/framework/memory/budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <cstddef>
#include <cstdint>
#include <span>

namespace beyond_the_stars::pathfinding_detail {
struct PreparedPathQuery;
}
namespace beyond_the_stars::routing_detail {
/// Capture each accepted directed cost once, then allocate exact portal storage.
/// Nodes/cell certificates are immutable. Scratch and output share the query budget.
/// Failure remains private to the unpublished graph; host callbacks are never replayed.
[[nodiscard]] PathStatus
captureVolumeRoutingEdges(const pathfinding_detail::PreparedPathQuery&,
                          std::span<const NavigationConnectivityNode>,
                          std::span<const std::uint8_t> traversable,
                          std::size_t maximumPortals,
                          foundation_detail::BudgetVector<NavigationPortal>&);
} // namespace beyond_the_stars::routing_detail
