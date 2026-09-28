#pragma once
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <memory>
#include <shared_mutex>

namespace beyond_the_stars::connectivity_detail {
struct Snapshot {
    std::uint64_t generation{};
    std::vector<NavigationConnectivityNode> nodes;
    std::vector<NavigationPortal> portals;
    ConnectivityCostMode costMode{ConnectivityCostMode::geometric};
};
struct SnapshotAccess {
    static std::shared_ptr<NavigationConnectivityGraph>
    copy(const NavigationConnectivityGraph& graph) {
        std::shared_lock lock(graph.mutex_);
        auto result = std::make_shared<NavigationConnectivityGraph>();
        result->nodes_ = graph.nodes_;
        result->portals_ = graph.portals_;
        result->indices_ = graph.indices_;
        result->outgoing_ = graph.outgoing_;
        result->generation_ = graph.generation_;
        result->costMode_ = graph.costMode_;
        return result;
    }
    static bool capture(const NavigationConnectivityGraph& graph,
                        std::size_t maximumNodes,
                        std::size_t maximumPortals,
                        Snapshot& out) {
        std::shared_lock lock(graph.mutex_);
        if (graph.nodes_.size() > maximumNodes || graph.portals_.size() > maximumPortals)
            return false;
        out = {graph.generation_, graph.nodes_, graph.portals_, graph.costMode_};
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
