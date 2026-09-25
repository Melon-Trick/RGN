#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstdint>
#include <vector>

namespace beyond_the_stars {

/// Stable node identifier within one published topology generation. Zero is invalid.
using NavigationTopologyNodeId = std::uint64_t;

/// Directed connection between two provider/volume topology nodes.
struct NavigationPortal {
    /// Source topology node.
    NavigationTopologyNodeId from{};
    /// Destination topology node.
    NavigationTopologyNodeId to{};
    /// Last world-space point inside the source node.
    Vec3 exit{};
    /// First world-space point inside the destination node.
    Vec3 entry{};
    /// Non-negative cost added when crossing the portal; the entire edge objective when
    /// the owning connectivity graph uses ConnectivityCostMode::explicitCost.
    float traversalCost{};
    /// Opaque application/provider payload preserved in routes.
    std::uint64_t userData{};

    /// Validates identifiers, finite endpoints and non-negative finite cost.
    [[nodiscard]] bool valid() const noexcept {
        return from != 0 && to != 0 && from != to && exit.finite() && entry.finite()
               && std::isfinite(traversalCost) && traversalCost >= 0.0F;
    }
};

/// Ordered coarse route through topology nodes and their connecting portals.
///
/// A route constrains later fine pathfinding; it does not itself contain a collision-validated
/// continuous path. topologyGeneration lets consumers reject routes after topology replacement.
struct NavigationRoute {
    /// Ordered topology nodes, including start and destination nodes.
    std::vector<NavigationTopologyNodeId> nodes;
    /// Directed portal between every adjacent pair of nodes.
    std::vector<NavigationPortal> portals;
    /// Non-negative coarse estimated cost used for diagnostics/scheduling.
    float estimatedCost{};
    /// Generation of the connectivity graph that produced this route.
    std::uint64_t topologyGeneration{};

    /// Validates route cardinality, cost and portal/node continuity.
    [[nodiscard]] bool valid() const noexcept {
        if (nodes.empty() || portals.size() + 1 != nodes.size() || !std::isfinite(estimatedCost)
            || estimatedCost < 0.0F)
            return false;
        for (std::size_t index = 0; index < portals.size(); ++index)
            if (!portals[index].valid() || portals[index].from != nodes[index]
                || portals[index].to != nodes[index + 1])
                return false;
        return true;
    }

    /// Enables idiomatic success checks while preserving the full route value.
    [[nodiscard]] explicit operator bool() const noexcept {
        return valid();
    }
};

} // namespace beyond_the_stars
