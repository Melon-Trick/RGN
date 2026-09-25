#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/spatial/spatial_math.h>
#include <beyond_the_stars/world/topology/connectivity_snapshot.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <queue>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

NavigationPortal geometricPortal(const NavigationConnectivityNode& from,
                                 const NavigationConnectivityNode& to) {
    Vec3 exit;
    Vec3 entry;
    if (from.bounds.intersects(to.bounds)) {
        const Aabb overlap{{std::max(from.bounds.min.x, to.bounds.min.x),
                            std::max(from.bounds.min.y, to.bounds.min.y),
                            std::max(from.bounds.min.z, to.bounds.min.z)},
                           {std::min(from.bounds.max.x, to.bounds.max.x),
                            std::min(from.bounds.max.y, to.bounds.max.y),
                            std::min(from.bounds.max.z, to.bounds.max.z)}};
        exit = overlap.center();
        entry = exit;
    } else {
        exit = from.bounds.closestPoint(to.bounds.center());
        entry = to.bounds.closestPoint(from.bounds.center());
    }
    return {from.id, to.id, exit, entry, 0.0F, 0};
}

float nodeMeasure(const NavigationConnectivityNode& node) noexcept {
    const Vec3 size = node.bounds.size();
    return size.x * size.y * size.z;
}

} // namespace

bool NavigationConnectivityGraph::rebuild(std::span<const NavigationConnectivityNode> nodes,
                                          float maximumConnectionGap) {
    if (!std::isfinite(maximumConnectionGap) || maximumConnectionGap < 0.0F)
        return false;
    std::vector<NavigationConnectivityNode> rebuilt(nodes.begin(), nodes.end());
    std::unordered_set<NavigationTopologyNodeId> ids;
    ids.reserve(rebuilt.size());
    for (const auto& node : rebuilt)
        if (node.id == 0 || !node.bounds.valid() || !ids.insert(node.id).second)
            return false;

    std::vector<NavigationPortal> portals;
    for (std::size_t first = 0; first < rebuilt.size(); ++first)
        for (std::size_t second = first + 1; second < rebuilt.size(); ++second)
            if (boxDistance(rebuilt[first].bounds, rebuilt[second].bounds)
                <= maximumConnectionGap) {
                portals.push_back(geometricPortal(rebuilt[first], rebuilt[second]));
                portals.push_back(geometricPortal(rebuilt[second], rebuilt[first]));
            }
    return publish(std::move(rebuilt), std::move(portals));
}

bool NavigationConnectivityGraph::rebuild(std::span<const NavigationConnectivityNode> nodes,
                                          std::span<const NavigationPortal> portals) {
    return publish(std::vector<NavigationConnectivityNode>(nodes.begin(), nodes.end()),
                   std::vector<NavigationPortal>(portals.begin(), portals.end()));
}

bool NavigationConnectivityGraph::rebuild(std::span<const NavigationConnectivityNode> nodes,
                                          std::span<const NavigationPortal> portals,
                                          ConnectivityCostMode costs) {
    if (costs != ConnectivityCostMode::geometric && costs != ConnectivityCostMode::explicitCost)
        return false;
    return publish(std::vector<NavigationConnectivityNode>(nodes.begin(), nodes.end()),
                   std::vector<NavigationPortal>(portals.begin(), portals.end()),
                   costs);
}

bool NavigationConnectivityGraph::publish(std::vector<NavigationConnectivityNode> nodes,
                                          std::vector<NavigationPortal> portals,
                                          ConnectivityCostMode costs) {
    std::sort(nodes.begin(), nodes.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.id < rhs.id;
    });
    std::unordered_map<NavigationTopologyNodeId, std::size_t> indices;
    indices.reserve(nodes.size());
    for (std::size_t index = 0; index < nodes.size(); ++index)
        if (nodes[index].id == 0 || !nodes[index].bounds.valid()
            || !indices.emplace(nodes[index].id, index).second)
            return false;

    std::sort(portals.begin(), portals.end(), [](const auto& lhs, const auto& rhs) {
        if (lhs.from != rhs.from)
            return lhs.from < rhs.from;
        if (lhs.to != rhs.to)
            return lhs.to < rhs.to;
        if (lhs.traversalCost != rhs.traversalCost)
            return lhs.traversalCost < rhs.traversalCost;
        if (lhs.exit.x != rhs.exit.x)
            return lhs.exit.x < rhs.exit.x;
        if (lhs.exit.y != rhs.exit.y)
            return lhs.exit.y < rhs.exit.y;
        return lhs.exit.z < rhs.exit.z;
    });
    std::vector<std::vector<std::size_t>> outgoing(nodes.size());
    for (std::size_t index = 0; index < portals.size(); ++index) {
        const NavigationPortal& portal = portals[index];
        const auto from = indices.find(portal.from);
        const auto to = indices.find(portal.to);
        if (!portal.valid() || from == indices.end() || to == indices.end()
            || !nodes[from->second].bounds.contains(portal.exit, 1.0e-4F)
            || !nodes[to->second].bounds.contains(portal.entry, 1.0e-4F))
            return false;
        outgoing[from->second].push_back(index);
    }

    std::unique_lock lock(mutex_);
    nodes_ = std::move(nodes);
    portals_ = std::move(portals);
    indices_ = std::move(indices);
    outgoing_ = std::move(outgoing);
    costMode_ = costs;
    ++generation_;
    return true;
}

void NavigationConnectivityGraph::clear() {
    std::unique_lock lock(mutex_);
    nodes_.clear();
    portals_.clear();
    indices_.clear();
    outgoing_.clear();
    ++generation_;
}

NavigationRoute NavigationConnectivityGraph::route(Vec3 start, Vec3 goal) const {
    if (!start.finite() || !goal.finite())
        return {};
    std::shared_lock lock(mutex_);
    std::size_t startIndex = nodes_.size();
    std::size_t goalIndex = nodes_.size();
    for (std::size_t index = 0; index < nodes_.size(); ++index) {
        if (nodes_[index].bounds.contains(start)
            && (startIndex == nodes_.size()
                || nodeMeasure(nodes_[index]) < nodeMeasure(nodes_[startIndex])))
            startIndex = index;
        if (nodes_[index].bounds.contains(goal)
            && (goalIndex == nodes_.size()
                || nodeMeasure(nodes_[index]) < nodeMeasure(nodes_[goalIndex])))
            goalIndex = index;
    }
    if (startIndex == nodes_.size() || goalIndex == nodes_.size())
        return {};
    return routeByIndex(startIndex, goalIndex);
}

NavigationRoute NavigationConnectivityGraph::route(NavigationTopologyNodeId start,
                                                   NavigationTopologyNodeId goal) const {
    std::shared_lock lock(mutex_);
    const auto startIndex = indices_.find(start);
    const auto goalIndex = indices_.find(goal);
    if (startIndex == indices_.end() || goalIndex == indices_.end())
        return {};
    return routeByIndex(startIndex->second, goalIndex->second);
}

NavigationRoute NavigationConnectivityGraph::routeByIndex(std::size_t start,
                                                          std::size_t goal) const {
    NavigationRoute result;
    result.topologyGeneration = generation_;
    if (start >= nodes_.size() || goal >= nodes_.size())
        return result;
    if (start == goal) {
        result.nodes.push_back(nodes_[start].id);
        return result;
    }

    struct Entry {
        float cost{};
        std::size_t node{};
    };
    struct Greater {
        bool operator()(const Entry& lhs, const Entry& rhs) const noexcept {
            return lhs.cost > rhs.cost;
        }
    };
    std::priority_queue<Entry, std::vector<Entry>, Greater> pending;
    std::vector<float> costs(nodes_.size(), std::numeric_limits<float>::infinity());
    std::vector<std::size_t> parents(nodes_.size(), nodes_.size());
    std::vector<std::size_t> parentPortals(nodes_.size(), portals_.size());
    costs[start] = 0.0F;
    pending.push({0.0F, start});
    while (!pending.empty()) {
        const Entry current = pending.top();
        pending.pop();
        if (current.cost > costs[current.node] + 1.0e-5F)
            continue;
        if (current.node == goal)
            break;
        for (const std::size_t portalIndex : outgoing_[current.node]) {
            const NavigationPortal& portal = portals_[portalIndex];
            const std::size_t next = indices_.at(portal.to);
            const float edgeCost = connectivity_detail::edgeCost(
                nodes_[current.node], portal, nodes_[next], costMode_);
            const float candidate = current.cost + edgeCost;
            if (candidate + 1.0e-5F >= costs[next])
                continue;
            costs[next] = candidate;
            parents[next] = current.node;
            parentPortals[next] = portalIndex;
            pending.push({candidate, next});
        }
    }
    if (!std::isfinite(costs[goal]))
        return result;

    for (std::size_t cursor = goal;; cursor = parents[cursor]) {
        result.nodes.push_back(nodes_[cursor].id);
        if (cursor == start)
            break;
        if (parents[cursor] == nodes_.size() || parentPortals[cursor] == portals_.size()) {
            result.nodes.clear();
            return result;
        }
        result.portals.push_back(portals_[parentPortals[cursor]]);
    }
    std::reverse(result.nodes.begin(), result.nodes.end());
    std::reverse(result.portals.begin(), result.portals.end());
    result.estimatedCost = costs[goal];
    return result;
}

std::vector<NavigationConnectivityNode> NavigationConnectivityGraph::nodes() const {
    std::shared_lock lock(mutex_);
    return nodes_;
}

std::vector<NavigationPortal> NavigationConnectivityGraph::portals() const {
    std::shared_lock lock(mutex_);
    return portals_;
}

std::uint64_t NavigationConnectivityGraph::generation() const noexcept {
    std::shared_lock lock(mutex_);
    return generation_;
}

NavigationConnectivityInfo NavigationConnectivityGraph::info() const noexcept {
    std::shared_lock lock(mutex_);
    return {nodes_.size(), portals_.size(), generation_};
}

} // namespace beyond_the_stars
