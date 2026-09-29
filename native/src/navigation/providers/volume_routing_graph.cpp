#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/volume_corridor_capture.h>
#include <beyond_the_stars/planning/core/volume_query_policy.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/planning/search/path_reconstruction.h>
#include <beyond_the_stars/planning/search/search_cost.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <utility>

#include "beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h"
#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/core/query_policy_invocation.h"
#include "beyond_the_stars/planning/search/path_query.h"
#include "beyond_the_stars/planning/search/search_context.h"
#include "beyond_the_stars/world/geometry/voxel_grid_geometry.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars {
namespace {
using namespace pathfinding_detail;
class VolumeRoutingGraph final : public NavigationProviderGraph {
public:
    explicit VolumeRoutingGraph(std::shared_ptr<const Volume> source, const QueryOptions& options)
        : volume_(std::move(source)), budget_(options.execution.memoryBudget),
          memory_(budget_ ? std::make_unique<foundation_detail::BudgetMemoryResource>(*budget_)
                          : nullptr),
          nodes_(memory_.get()), portals_(memory_.get()), policy_(options.pathPolicy()),
          custom_(options.policies) {}
    std::span<const NavigationConnectivityNode> nodes() const noexcept override {
        return nodes_;
    }
    std::span<const NavigationPortal> portals() const noexcept override {
        return portals_;
    }
    NavigationTopologyNodeId identity(Int3 coordinate) const noexcept {
        const auto size = volume_->dimensions();
        return 1 + static_cast<std::uint64_t>(coordinate.x)
               + static_cast<std::uint64_t>(size.x)
                     * (static_cast<std::uint64_t>(coordinate.y)
                        + static_cast<std::uint64_t>(size.y)
                              * static_cast<std::uint64_t>(coordinate.z));
    }
    Int3 coordinate(NavigationTopologyNodeId node) const noexcept {
        const auto size = volume_->dimensions();
        const auto x = static_cast<std::uint64_t>(size.x), y = static_cast<std::uint64_t>(size.y);
        --node;
        return {static_cast<std::int32_t>(node % x),
                static_cast<std::int32_t>((node / x) % y),
                static_cast<std::int32_t>(node / x / y)};
    }
    std::optional<NavigationTopologyNodeId> project(Vec3 point,
                                                    const QueryOptions& options) const override {
        if (!point.finite() || options.pathPolicy() != policy_ || options.policies != custom_)
            return {};
        std::optional<foundation_detail::BudgetMemoryResource> scratch;
        if (options.execution.memoryBudget)
            scratch.emplace(*options.execution.memoryBudget);
        const auto cell = volume_->closestFree(point,
                                               options.traversal.agentRadius,
                                               options.search.maximumExpandedNodes,
                                               scratch ? &*scratch : nullptr);
        return cell ? std::optional{identity(*cell)} : std::nullopt;
    }
    PathStatus build(const QueryOptions& options, const NavigationIncrementalSettings& limits) {
        const auto size = volume_->dimensions();
        const auto x = static_cast<std::uint64_t>(size.x), y = static_cast<std::uint64_t>(size.y),
                   z = static_cast<std::uint64_t>(size.z);
        // Bound the enumeration itself, including blocked cells, before allocating or scanning.
        if (!x || !y || !z || x > limits.maximumNodes || y > limits.maximumNodes / x
            || z > limits.maximumNodes / x / y)
            return PathStatus::budgetExceeded;
        const PreparedPathQuery query{
            *volume_, {}, {}, options, {}, {}, volume_->revision(), nullptr, memory_.get()};
        SearchContext context(memory_.get());
        // Certify body clearance once per fine cell. Every outgoing edge reuses this immutable
        // certificate; diagonal, cost and host-policy checks still run on each directed edge.
        foundation_detail::BudgetVector<std::uint8_t> traversable(memory_.get());
        traversable.resize(static_cast<std::size_t>(x * y * z));
        for (std::int32_t k = 0; k < size.z; ++k)
            for (std::int32_t j = 0; j < size.y; ++j)
                for (std::int32_t i = 0; i < size.x; ++i) {
                    if (const auto stopped = queryInterruption(options))
                        return stopped->status;
                    const Int3 cell{i, j, k};
                    if (!volume_->traversable(cell, options.traversal.agentRadius))
                        continue;
                    traversable[identity(cell) - 1] = 1;
                    nodes_.push_back({identity(cell), volume_->voxelBounds(cell)});
                }
        for (const auto& node : nodes_) {
            if (const auto stopped = queryInterruption(options))
                return stopped->status;
            const auto cell = coordinate(node.id);
            for (const auto direction :
                 detail::voxelNeighbourDirections(options.search.connectivity)) {
                const auto next = cell + direction;
                if (!volume_->contains(next) || !traversable[identity(next) - 1])
                    continue;
                if (options.policies.queryFilter
                    && !options.policies.queryFilter->allow(*volume_, cell, next))
                    continue;
                if (!diagonalTransitionAllowed(query, context, cell, next))
                    continue;
                const auto cost = transitionCost(query, cell, next);
                if (!std::isfinite(cost) || cost < 0)
                    continue;
                if (portals_.size() == limits.maximumPortals)
                    return PathStatus::budgetExceeded;
                portals_.push_back({identity(cell),
                                    identity(next),
                                    volume_->voxelCenter(cell),
                                    volume_->voxelCenter(next),
                                    cost,
                                    0});
            }
        }
        return nodes_.empty() ? PathStatus::noPath : PathStatus::success;
    }
    PathResult materializeImpl(Vec3 start,
                               Vec3 goal,
                               const NavigationRoute& route,
                               std::size_t expanded,
                               const QueryOptions& options) const {
        if (!route.valid())
            return {PathStatus::invalidRequest, {}, "invalid retained voxel route"};
        for (const auto node : route.nodes) {
            const auto found =
                std::ranges::lower_bound(nodes_, node, {}, &NavigationConnectivityNode::id);
            if (found == nodes_.end() || found->id != node)
                return {PathStatus::invalidRequest, {}, "unknown retained voxel node"};
        }
        for (const auto& edge : route.portals) {
            const auto key = std::pair{edge.from, edge.to};
            const auto found = std::ranges::lower_bound(portals_, key, {}, [](const auto& portal) {
                return std::pair{portal.from, portal.to};
            });
            if (found == portals_.end() || found->from != edge.from || found->to != edge.to
                || found->exit != edge.exit || found->entry != edge.entry
                || found->traversalCost != edge.traversalCost)
                return {PathStatus::invalidRequest, {}, "uncertified retained voxel edge"};
        }
        std::optional<foundation_detail::BudgetMemoryResource> scratch;
        if (options.execution.memoryBudget)
            scratch.emplace(*options.execution.memoryBudget);
        auto* memory = scratch ? &*scratch : nullptr;
        const auto from = coordinate(route.nodes.front()), to = coordinate(route.nodes.back());
        const PreparedPathQuery query{
            *volume_, start, goal, options, from, to, volume_->revision(), nullptr, memory};
        SearchContext context(memory);
        context.reachedGoal = true;
        context.bestCoordinate = to;
        context.expandedNodes = expanded;
        float cost{};
        for (std::size_t i = 0; i < route.nodes.size(); ++i) {
            if (i)
                cost += route.portals[i - 1].traversalCost;
            auto& record = context.records[coordinate(route.nodes[i])];
            record.pathCost = cost;
            record.parent = coordinate(route.nodes[i ? i - 1 : 0]);
            record.hasParent = true;
        }
        auto result =
            from == to ? buildTrivialPath(query) : buildSearchResult(query, std::move(context));
        if (result && options.postProcessing.maximumCorridorCells > 0) {
            const auto status = captureVolumeCorridor(*volume_, result.path, options);
            if (status != PathStatus::success)
                return {status, {}, "retained voxel corridor refused"};
        }
        return result;
    }
    PathResult materialize(Vec3 start,
                           Vec3 goal,
                           const NavigationRoute& route,
                           std::size_t expanded,
                           const QueryOptions& options) const override {
        if (!start.finite() || !goal.finite() || options.pathPolicy() != policy_
            || options.policies != custom_)
            return {PathStatus::invalidRequest, {}, "incompatible retained voxel policy"};
        if (!options.policies.generic)
            return materializeImpl(start, goal, route, expanded, options);
        query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                       &options.execution);
        if (invocation.failed())
            return invocation.finish({});
        const VolumeQueryPolicy adapter(*volume_, options, invocation);
        return invocation.validatePath(
            materializeImpl(start, goal, route, expanded, adapter.adapt()),
            {navigation_domains::volume, volume_->id(), volume_->revision()});
    }

private:
    std::shared_ptr<const Volume> volume_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    std::unique_ptr<foundation_detail::BudgetMemoryResource> memory_;
    foundation_detail::BudgetVector<NavigationConnectivityNode> nodes_;
    foundation_detail::BudgetVector<NavigationPortal> portals_;
    QueryPathPolicy policy_;
    QueryPolicySet custom_;
};
} // namespace
NavigationProviderGraphCapture VolumeNavigationProvider::captureRoutingGraph(
    const QueryOptions& options, const NavigationIncrementalSettings& limits) const try {
    if (!volume_ || !options.valid() || !limits.valid() || options.search.allowPartial
        || (options.search.algorithm != SearchAlgorithm::aStar
            && options.search.algorithm != SearchAlgorithm::dijkstra)
        || options.policies.heuristicCalculator || options.execution.observer)
        return {PathStatus::invalidRequest, {}, "unsupported retained voxel query configuration"};
    auto source = volume_->immutableSnapshot();
    auto snapshot = std::make_shared<VolumeRoutingGraph>(source, options);
    PathStatus status{PathStatus::invalidRequest};
    if (options.policies.generic) {
        query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                       &options.execution);
        if (invocation.failed() || invocation.uses(QueryPolicyOperation::heuristic))
            return {PathStatus::invalidRequest,
                    {},
                    "retained voxel solver requires its own admissible heuristic"};
        const VolumeQueryPolicy adapter(*source, options, invocation);
        auto result = invocation.finish({snapshot->build(adapter.adapt(), limits), {}, {}});
        status = result.status;
    } else {
        status = snapshot->build(options, limits);
    }
    return {status,
            status == PathStatus::success ? std::move(snapshot) : nullptr,
            status == PathStatus::success ? "" : "fine voxel graph capture refused"};
} catch (const std::bad_alloc&) {
    return {PathStatus::budgetExceeded, {}, "fine voxel graph allocation refused"};
}
} // namespace beyond_the_stars
