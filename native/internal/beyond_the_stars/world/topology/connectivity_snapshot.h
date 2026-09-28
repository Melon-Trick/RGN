#pragma once
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <memory>
#include <shared_mutex>
#include <unordered_map>

namespace beyond_the_stars::connectivity_detail {
// Published topology is immutable. Captures and independent graph handles may share it;
// rebuilding a handle replaces its publication without changing existing readers.
struct GraphStorage {
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    std::unordered_map<NavigationTopologyNodeId, std::size_t> indices;
    std::vector<std::vector<std::size_t>> outgoing;
    ConnectivityCostMode costMode{ConnectivityCostMode::geometric};
};
struct Snapshot {
    std::uint64_t generation{};
    std::shared_ptr<const GraphStorage> storage;
    std::span<const NavigationConnectivityNode> nodes;
    std::span<const NavigationPortal> portals;
    ConnectivityCostMode costMode{ConnectivityCostMode::geometric};
};
struct SnapshotAccess {
    static std::shared_ptr<NavigationConnectivityGraph>
    copy(const NavigationConnectivityGraph& graph) {
        std::shared_lock lock(graph.mutex_);
        auto result = std::make_shared<NavigationConnectivityGraph>();
        result->storage_ = graph.storage_;
        result->generation_ = graph.generation_;
        return result;
    }
    static bool capture(const NavigationConnectivityGraph& graph,
                        std::size_t maximumNodes,
                        std::size_t maximumPortals,
                        Snapshot& out) {
        std::shared_lock lock(graph.mutex_);
        const auto& data = *graph.storage_;
        if (data.nodes.size() > maximumNodes || data.portals.size() > maximumPortals)
            return false;
        out = {graph.generation_, graph.storage_, data.nodes, data.portals, data.costMode};
        return true;
    }
};
inline float edgeCost(const NavigationConnectivityNode& from,
                      const NavigationPortal& portal,
                      const NavigationConnectivityNode& to,
                      ConnectivityCostMode costs = ConnectivityCostMode::geometric) noexcept {
    if (costs == ConnectivityCostMode::explicitCost)
        return portal.traversalCost;
    return distance(from.bounds.center(), portal.exit) + distance(portal.exit, portal.entry)
           + distance(portal.entry, to.bounds.center()) + portal.traversalCost;
}
} // namespace beyond_the_stars::connectivity_detail
