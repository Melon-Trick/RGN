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
#include <memory>
#include <mutex>
#include <queue>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h"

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

NavigationConnectivityGraph::NavigationConnectivityGraph()
    : storage_(std::make_shared<const connectivity_detail::GraphStorage>()) {}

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
    return publish(rebuilt, portals);
}

bool NavigationConnectivityGraph::rebuild(std::span<const NavigationConnectivityNode> nodes,
                                          std::span<const NavigationPortal> portals) {
    return publish(nodes, portals);
}

bool NavigationConnectivityGraph::rebuild(std::span<const NavigationConnectivityNode> nodes,
                                          std::span<const NavigationPortal> portals,
                                          ConnectivityCostMode costs) {
    if (costs != ConnectivityCostMode::geometric && costs != ConnectivityCostMode::explicitCost)
        return false;
    return publish(nodes, portals, costs);
}

bool NavigationConnectivityGraph::publish(std::span<const NavigationConnectivityNode> sourceNodes,
                                          std::span<const NavigationPortal> sourcePortals,
                                          ConnectivityCostMode costs,
                                          const std::shared_ptr<RetainedMemoryBudget>& budget) {
    auto publication = std::allocate_shared<connectivity_detail::GraphStorage>(
        foundation_detail::SharedBudgetAllocator<connectivity_detail::GraphStorage>(budget.get()),
        budget);
    auto& nodes = publication->nodes;
    auto& portals = publication->portals;
    auto& indices = publication->indices;
    auto& outgoing = publication->outgoing;
    nodes.assign(sourceNodes.begin(), sourceNodes.end());
    portals.assign(sourcePortals.begin(), sourcePortals.end());
    std::sort(nodes.begin(), nodes.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.id < rhs.id;
    });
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
    outgoing.reserve(nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i)
        outgoing.emplace_back(foundation_detail::SharedBudgetAllocator<std::size_t>(budget.get()));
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

    publication->costMode = costs;
    std::unique_lock lock(mutex_);
    storage_ = std::move(publication);
    ++generation_;
    return true;
}

void NavigationConnectivityGraph::clear() {
    auto publication = std::make_shared<connectivity_detail::GraphStorage>();
    std::unique_lock lock(mutex_);
    publication->costMode = storage_->costMode;
    storage_ = std::move(publication);
    ++generation_;
}

NavigationRoute NavigationConnectivityGraph::route(Vec3 start, Vec3 goal) const {
    if (!start.finite() || !goal.finite())
        return {};
    std::shared_lock lock(mutex_);
    std::size_t startIndex = storage_->nodes.size();
    std::size_t goalIndex = storage_->nodes.size();
    for (std::size_t index = 0; index < storage_->nodes.size(); ++index) {
        if (storage_->nodes[index].bounds.contains(start)
            && (startIndex == storage_->nodes.size()
                || nodeMeasure(storage_->nodes[index]) < nodeMeasure(storage_->nodes[startIndex])))
            startIndex = index;
        if (storage_->nodes[index].bounds.contains(goal)
            && (goalIndex == storage_->nodes.size()
                || nodeMeasure(storage_->nodes[index]) < nodeMeasure(storage_->nodes[goalIndex])))
            goalIndex = index;
    }
    if (startIndex == storage_->nodes.size() || goalIndex == storage_->nodes.size())
        return {};
    return routeByIndex(startIndex, goalIndex);
}

NavigationRoute NavigationConnectivityGraph::route(NavigationTopologyNodeId start,
                                                   NavigationTopologyNodeId goal) const {
    std::shared_lock lock(mutex_);
    const auto startIndex = storage_->indices.find(start);
    const auto goalIndex = storage_->indices.find(goal);
    if (startIndex == storage_->indices.end() || goalIndex == storage_->indices.end())
        return {};
    return routeByIndex(startIndex->second, goalIndex->second);
}

NavigationRoute NavigationConnectivityGraph::routeByIndex(std::size_t start,
                                                          std::size_t goal) const {
    NavigationRoute result;
    result.topologyGeneration = generation_;
    if (start >= storage_->nodes.size() || goal >= storage_->nodes.size())
        return result;
    if (start == goal) {
        result.nodes.push_back(storage_->nodes[start].id);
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
    std::vector<float> costs(storage_->nodes.size(), std::numeric_limits<float>::infinity());
    std::vector<std::size_t> parents(storage_->nodes.size(), storage_->nodes.size());
    std::vector<std::size_t> parentPortals(storage_->nodes.size(), storage_->portals.size());
    costs[start] = 0.0F;
    pending.push({0.0F, start});
    while (!pending.empty()) {
        const Entry current = pending.top();
        pending.pop();
        if (current.cost > costs[current.node] + 1.0e-5F)
            continue;
        if (current.node == goal)
            break;
        for (const std::size_t portalIndex : storage_->outgoing[current.node]) {
            const NavigationPortal& portal = storage_->portals[portalIndex];
            const std::size_t next = storage_->indices.at(portal.to);
            const float edgeCost = connectivity_detail::edgeCost(
                storage_->nodes[current.node], portal, storage_->nodes[next], storage_->costMode);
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
        result.nodes.push_back(storage_->nodes[cursor].id);
        if (cursor == start)
            break;
        if (parents[cursor] == storage_->nodes.size()
            || parentPortals[cursor] == storage_->portals.size()) {
            result.nodes.clear();
            return result;
        }
        result.portals.push_back(storage_->portals[parentPortals[cursor]]);
    }
    std::reverse(result.nodes.begin(), result.nodes.end());
    std::reverse(result.portals.begin(), result.portals.end());
    result.estimatedCost = costs[goal];
    return result;
}

std::vector<NavigationConnectivityNode> NavigationConnectivityGraph::nodes() const {
    std::shared_lock lock(mutex_);
    return {storage_->nodes.begin(), storage_->nodes.end()};
}

std::vector<NavigationPortal> NavigationConnectivityGraph::portals() const {
    std::shared_lock lock(mutex_);
    return {storage_->portals.begin(), storage_->portals.end()};
}

std::uint64_t NavigationConnectivityGraph::generation() const noexcept {
    std::shared_lock lock(mutex_);
    return generation_;
}

NavigationConnectivityInfo NavigationConnectivityGraph::info() const noexcept {
    std::shared_lock lock(mutex_);
    return {storage_->nodes.size(), storage_->portals.size(), generation_};
}

} // namespace beyond_the_stars
