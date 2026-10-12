#pragma once
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <memory>
#include <shared_mutex>
#include <unordered_map>

namespace rgn::connectivity_detail {
// Published topology is immutable. Captures and independent graph handles may share it;
// rebuilding a handle replaces its publication without changing existing readers.
// Outgoing entries are ascending indices into the published portal array, preserving
// the first-equal successor choice for incremental edge updates and complete scans.
struct GraphStorage {
    using Adjacency = foundation_detail::SharedBudgetVector<std::size_t>;
    explicit GraphStorage(std::shared_ptr<RetainedMemoryBudget> ledger = {})
        : budget(std::move(ledger)),
          nodes(foundation_detail::SharedBudgetAllocator<NavigationConnectivityNode>(budget.get())),
          portals(foundation_detail::SharedBudgetAllocator<NavigationPortal>(budget.get())),
          indices(foundation_detail::SharedBudgetAllocator<
                  std::pair<const NavigationTopologyNodeId, std::size_t>>(budget.get())),
          outgoing(foundation_detail::SharedBudgetAllocator<Adjacency>(budget.get())) {}
    std::shared_ptr<RetainedMemoryBudget> budget;
    foundation_detail::SharedBudgetVector<NavigationConnectivityNode> nodes;
    foundation_detail::SharedBudgetVector<NavigationPortal> portals;
    foundation_detail::SharedBudgetMap<NavigationTopologyNodeId, std::size_t> indices;
    foundation_detail::SharedBudgetVector<Adjacency> outgoing;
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
    static bool rebuild(NavigationConnectivityGraph& graph,
                        std::span<const NavigationConnectivityNode> nodes,
                        std::span<const NavigationPortal> portals,
                        const std::shared_ptr<RetainedMemoryBudget>& budget) {
        return graph.publish(nodes, portals, ConnectivityCostMode::explicitCost, budget);
    }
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
} // namespace rgn::connectivity_detail
