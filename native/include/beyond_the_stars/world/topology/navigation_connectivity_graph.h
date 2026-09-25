#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_topology.h>

#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {
namespace connectivity_detail {
struct SnapshotAccess;
}

/// Whether portal cost supplements geometry or is the complete edge objective supplied by a
/// domain adapter. Explicit costs support cheap/custom transitions without double-counting
/// distance.
enum class ConnectivityCostMode : std::uint32_t {
    geometric,
    explicitCost
};

/// Coarse routing node identified by world bounds.
struct NavigationConnectivityNode {
    NavigationTopologyNodeId id{};
    Aabb bounds{};
};

/// Counts captured from one graph generation.
struct NavigationConnectivityInfo {
    std::size_t nodeCount{}, portalCount{};
    std::uint64_t generation{};
};

/// Thread-safe immutable-on-publish graph for coarse chunk/provider routing.
class NavigationConnectivityGraph final {
public:
    /// Rebuilds implicit bidirectional portals between geometrically adjacent nodes.
    [[nodiscard]] bool rebuild(std::span<const NavigationConnectivityNode> nodes,
                               float maximumConnectionGap = 0.0F);
    [[nodiscard]] bool rebuild(std::span<const NavigationConnectivityNode> nodes,
                               std::span<const NavigationPortal> portals);
    /// Explicit mode preserves world-space geometry but uses traversalCost as the complete edge
    /// objective. Failed validation preserves the previous graph, cost mode and generation.
    [[nodiscard]] bool rebuild(std::span<const NavigationConnectivityNode> nodes,
                               std::span<const NavigationPortal> portals,
                               ConnectivityCostMode costs);
    void clear();

    [[nodiscard]] NavigationRoute route(Vec3 start, Vec3 goal) const;
    [[nodiscard]] NavigationRoute route(NavigationTopologyNodeId start,
                                        NavigationTopologyNodeId goal) const;
    [[nodiscard]] std::vector<NavigationConnectivityNode> nodes() const;
    [[nodiscard]] std::vector<NavigationPortal> portals() const;
    [[nodiscard]] std::uint64_t generation() const noexcept;
    [[nodiscard]] NavigationConnectivityInfo info() const noexcept;

private:
    friend struct connectivity_detail::SnapshotAccess;
    [[nodiscard]] bool publish(std::vector<NavigationConnectivityNode> nodes,
                               std::vector<NavigationPortal> portals,
                               ConnectivityCostMode costs = ConnectivityCostMode::geometric);
    [[nodiscard]] NavigationRoute routeByIndex(std::size_t start, std::size_t goal) const;

    mutable std::shared_mutex mutex_;
    std::vector<NavigationConnectivityNode> nodes_;
    std::vector<NavigationPortal> portals_;
    std::unordered_map<NavigationTopologyNodeId, std::size_t> indices_;
    std::vector<std::vector<std::size_t>> outgoing_;
    std::uint64_t generation_{1};
    ConnectivityCostMode costMode_{ConnectivityCostMode::geometric};
};

} // namespace beyond_the_stars
