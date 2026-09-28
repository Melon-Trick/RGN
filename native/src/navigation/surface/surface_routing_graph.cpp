#include <beyond_the_stars/navigation/foundation/hash_mix.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_query_capabilities.h>
#include <beyond_the_stars/navigation/surface/surface_route_cost.h>
#include <beyond_the_stars/navigation/surface/surface_route_materialization.h>
#include <beyond_the_stars/navigation/surface/surface_routing_graph.h>
#include <beyond_the_stars/planning/core/query_capability_validation.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/navigation/surface/surface_graph.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/planning/incremental/navigation_provider_graph.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars::surface_detail {
namespace {
auto edgeKey(const NavigationPortal& edge) {
    return std::pair{edge.from, edge.to};
}
NavigationTopologyNodeId identity(const SurfacePatch& patch) {
    const auto vertex = [](Vec3 p) { return std::array{p.x, p.y, p.z}; };
    std::array vertices{
        vertex(patch.triangle.a), vertex(patch.triangle.b), vertex(patch.triangle.c)};
    std::ranges::sort(vertices);
    std::uint64_t hash = 1;
    const auto append = [&](const auto& values) {
        for (float value : values)
            hash = foundation_detail::mixHash64(
                hash ^ std::bit_cast<std::uint32_t>(value == 0 ? 0.F : value));
    };
    for (const auto& values : vertices)
        append(values);
    append(vertex(patch.normal));
    return hash == 0 ? 1 : hash;
}
class SurfaceRoutingGraph final : public NavigationProviderGraph {
public:
    SurfaceRoutingGraph(std::shared_ptr<const SurfaceGraph> graph, const QueryOptions& options)
        : graph_(std::move(graph)), budget_(options.execution.memoryBudget),
          memory_(budget_ ? std::make_unique<foundation_detail::BudgetMemoryResource>(*budget_)
                          : nullptr),
          nodes_(memory_.get()), portals_(memory_.get()), bindings_(memory_.get()),
          ids_(memory_.get()), policy_(options.pathPolicy()), custom_(options.policies) {}
    std::span<const NavigationConnectivityNode> nodes() const noexcept override {
        return nodes_;
    }
    std::span<const NavigationPortal> portals() const noexcept override {
        return portals_;
    }
    PathStatus build(const QueryOptions& options,
                     const NavigationIncrementalSettings& limits,
                     query_detail::QueryPolicyInvocation* host) {
        if (graph_->patches.size() > limits.maximumNodes)
            return PathStatus::budgetExceeded;
        ids_.resize(graph_->patches.size());
        for (std::size_t i = 0; i < graph_->patches.size(); ++i) {
            if (const auto status = query_detail::interruptionStatus(options.execution);
                status != PathStatus::success)
                return status;
            const auto& patch = graph_->patches[i];
            if (!patch.enabled)
                continue;
            const auto id = identity(patch);
            ids_[i] = id;
            bindings_.push_back({id, i});
            nodes_.push_back({id, patch.triangle.bounds()});
        }
        std::ranges::sort(bindings_, {}, &Binding::id);
        std::ranges::sort(nodes_, {}, &NavigationConnectivityNode::id);
        for (std::size_t i = 1; i < bindings_.size(); ++i)
            if (bindings_[i - 1].id == bindings_[i].id)
                return PathStatus::invalidRequest;
        for (const auto& binding : bindings_) {
            if (const auto status = query_detail::interruptionStatus(options.execution);
                status != PathStatus::success)
                return status;
            const auto& from = graph_->patches[binding.patch];
            for (const auto& neighbor : from.neighbours) {
                const auto& to = graph_->patches[neighbor.patch];
                if (!to.enabled)
                    continue;
                const auto cost = surfaceEdgeCost(*graph_, from, to, options, host);
                if (!std::isfinite(cost) || cost < 0)
                    continue;
                if (portals_.size() == limits.maximumPortals)
                    return PathStatus::budgetExceeded;
                const std::array vertices{from.triangle.a, from.triangle.b, from.triangle.c};
                const auto midpoint =
                    (vertices[neighbor.edge] + vertices[(neighbor.edge + 1U) % 3U]) * .5F;
                portals_.push_back({binding.id, ids_[neighbor.patch], midpoint, midpoint, cost, 0});
            }
        }
        std::ranges::sort(portals_, {}, edgeKey);
        return nodes_.empty() ? PathStatus::noPath : PathStatus::success;
    }
    std::optional<NavigationTopologyNodeId> project(Vec3 point,
                                                    const QueryOptions& options) const override {
        if (!point.finite() || !compatible(options))
            return {};
        const auto projected = projectOntoSurface(point, *graph_);
        return projected.patch == invalidPatchIndex ? std::nullopt
                                                    : std::optional{ids_[projected.patch]};
    }
    PathResult materialize(Vec3 start,
                           Vec3 goal,
                           const NavigationRoute& route,
                           std::size_t expanded,
                           const QueryOptions& options) const override {
        if (!start.finite() || !goal.finite() || !route.valid() || !compatible(options))
            return {PathStatus::invalidRequest, {}, "invalid retained surface route"};
        for (const auto& edge : route.portals) {
            const auto found = std::ranges::lower_bound(portals_, edgeKey(edge), {}, edgeKey);
            if (found == portals_.end() || edgeKey(*found) != edgeKey(edge)
                || found->exit != edge.exit || found->entry != edge.entry
                || found->traversalCost != edge.traversalCost)
                return {PathStatus::invalidRequest, {}, "uncertified retained surface edge"};
        }
        const auto from = projectOntoSurface(start, *graph_),
                   to = projectOntoSurface(goal, *graph_);
        if (from.patch == invalidPatchIndex || to.patch == invalidPatchIndex
            || ids_[from.patch] != route.nodes.front() || ids_[to.patch] != route.nodes.back())
            return {PathStatus::noPath, {}, "retained surface endpoints cannot be projected"};
        std::optional<foundation_detail::BudgetMemoryResource> scratch;
        if (options.execution.memoryBudget)
            scratch.emplace(*options.execution.memoryBudget);
        auto* memory = scratch ? &*scratch : nullptr;
        foundation_detail::BudgetVector<std::size_t> chain(memory);
        for (auto node : route.nodes) {
            const auto found = std::ranges::lower_bound(bindings_, node, {}, &Binding::id);
            if (found == bindings_.end() || found->id != node)
                return {PathStatus::invalidRequest, {}, "unknown retained surface patch"};
            chain.push_back(found->patch);
        }
        query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                       &options.execution);
        if (invocation.failed())
            return invocation.finish({});
        auto result = materializeSurfaceRoute(*graph_,
                                              chain,
                                              from.point,
                                              to.point,
                                              options,
                                              memory,
                                              expanded,
                                              route.estimatedCost,
                                              options.policies.generic ? &invocation : nullptr);
        return invocation.validatePath(
            std::move(result), {navigation_domains::surface, graph_->source, graph_->revision});
    }

private:
    struct Binding {
        NavigationTopologyNodeId id;
        std::size_t patch;
    };
    bool compatible(const QueryOptions& options) const {
        return options.pathPolicy() == policy_ && options.policies == custom_;
    }
    std::shared_ptr<const SurfaceGraph> graph_;
    std::shared_ptr<RetainedMemoryBudget> budget_;
    std::unique_ptr<foundation_detail::BudgetMemoryResource> memory_;
    foundation_detail::BudgetVector<NavigationConnectivityNode> nodes_;
    foundation_detail::BudgetVector<NavigationPortal> portals_;
    foundation_detail::BudgetVector<Binding> bindings_;
    foundation_detail::BudgetVector<NavigationTopologyNodeId> ids_;
    QueryPathPolicy policy_;
    QueryPolicySet custom_;
};
} // namespace
NavigationProviderGraphCapture
captureSurfaceRoutingGraph(std::shared_ptr<const SurfaceGraph> source,
                           const QueryOptions& options,
                           const NavigationIncrementalSettings& limits) {
    if (!source || source->patches.empty() || !options.valid() || !limits.valid()
        || options.search.allowPartial || options.execution.observer
        || query_detail::unsupportedRequestedFeatures(navigation_detail::surfaceQueryCapabilities(),
                                                      options)
        || (options.search.algorithm != SearchAlgorithm::aStar
            && options.search.algorithm != SearchAlgorithm::dijkstra))
        return {PathStatus::invalidRequest, {}, "unsupported retained surface configuration"};
    query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                   &options.execution);
    if (invocation.failed() || invocation.uses(QueryPolicyOperation::heuristic))
        return {PathStatus::invalidRequest, {}, "retained surface solver owns its heuristic"};
    auto graph = std::make_shared<SurfaceRoutingGraph>(std::move(source), options);
    const auto result = invocation.finish(
        {graph->build(options, limits, options.policies.generic ? &invocation : nullptr), {}, {}});
    return {result.status,
            result.status == PathStatus::success ? std::move(graph) : nullptr,
            result.status == PathStatus::success ? "" : "retained surface capture refused"};
}
} // namespace beyond_the_stars::surface_detail
