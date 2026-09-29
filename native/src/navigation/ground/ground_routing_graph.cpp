#include <beyond_the_stars/navigation/foundation/hash_mix.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/ground/ground_corridor_materialization.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/ground_query_projection.h>
#include <beyond_the_stars/navigation/ground/ground_query_scratch.h>
#include <beyond_the_stars/navigation/ground/ground_route_cost.h>
#include <beyond_the_stars/planning/core/query_capability_validation.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ground_query.h>
#include <ground_query_mesh.h>
#include <ground_query_status.h>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <utility>

#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/navigation/ground/ground_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/navigation_query_policy.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars::ground::routing_detail {
namespace {
std::array<float, 3> toGround(Vec3 p) {
    return {p.x, p.z, p.y};
}
Vec3 fromGround(const float* p) {
    return {p[0], p[2], p[1]};
}
auto edgeKey(const NavigationPortal& edge) {
    return std::pair{edge.from, edge.to};
}
} // namespace

struct GraphAccess {
    class Graph final : public NavigationProviderGraph {
    public:
        Graph(const GroundNavigationProvider& source, const QueryOptions& options)
            : state_(source.implementation_), owner_(source.retainedBudget_),
              budget_(options.execution.memoryBudget ? options.execution.memoryBudget : owner_),
              memory_(budget_ ? std::make_unique<foundation_detail::BudgetMemoryResource>(*budget_)
                              : nullptr),
              nodes_(memory_.get()), portals_(memory_.get()), bindings_(memory_.get()),
              references_(memory_.get()), policy_(options.pathPolicy()), custom_(options.policies) {
        }

        std::span<const NavigationConnectivityNode> nodes() const noexcept override {
            return nodes_;
        }
        std::span<const NavigationPortal> portals() const noexcept override {
            return portals_;
        }

        PathStatus build(const QueryOptions& options,
                         const NavigationIncrementalSettings& limits,
                         query_detail::QueryPolicyInvocation* host) {
            detail::QueryScratch scratch(
                *state_->query, *state_->mesh, state_->queryInUse, budget_);
            auto* query = scratch.get();
            if (!query)
                return PathStatus::budgetExceeded;
            btsGroundQueryQueryFilter filter;
            filter.setIncludeFlags(1);
            filter.setExcludeFlags(0);
            const auto& mesh = *state_->mesh;
            for (int i = 0; i < mesh.getMaxTiles(); ++i) {
                const auto* tile = mesh.getTile(i);
                if (!tile || !tile->header)
                    continue;
                const auto base = mesh.getPolyRefBase(tile);
                for (int j = 0; j < tile->header->polyCount; ++j) {
                    if (const auto status = query_detail::interruptionStatus(options.execution);
                        status != PathStatus::success)
                        return status;
                    const auto ref = base | static_cast<btsGroundQueryPolyRef>(j);
                    const auto& polygon = tile->polys[j];
                    if (!filter.passFilter(ref, tile, &polygon))
                        continue;
                    if (nodes_.size() == limits.maximumNodes)
                        return PathStatus::budgetExceeded;
                    const Vec3 first =
                        fromGround(tile->verts + static_cast<std::size_t>(polygon.verts[0]) * 3U);
                    Aabb bounds{first, first};
                    for (unsigned int k = 1; k < polygon.vertCount; ++k) {
                        const auto vertex = fromGround(
                            tile->verts + static_cast<std::size_t>(polygon.verts[k]) * 3U);
                        bounds = bounds.merged({vertex, vertex});
                    }
                    const auto id = identity(mesh, *tile, polygon, ref);
                    nodes_.push_back({id, bounds.expanded(state_->settings.cellHeight)});
                    bindings_.push_back({id, ref});
                }
            }
            std::ranges::sort(nodes_, {}, &NavigationConnectivityNode::id);
            std::ranges::sort(bindings_, {}, &Binding::id);
            for (std::size_t i = 1; i < bindings_.size(); ++i)
                if (bindings_[i - 1].id == bindings_[i].id)
                    return PathStatus::invalidRequest;
            references_ = bindings_;
            std::ranges::sort(references_, {}, &Binding::reference);
            auto halfPolicy = options.traversal;
            halfPolicy.fixedTraversalCost = 0;
            halfPolicy.actionWeight = 0;
            RouteCostContext costs(halfPolicy, state_->settings.agentRadius);
            if (btsGroundQueryStatusFailed(costs.clearance.init(&mesh, 128)))
                return PathStatus::budgetExceeded;
            costs.wallFilter = filter;
            costs.context = {navigation_domains::ground, state_->source, state_->source};
            for (const auto& binding : bindings_) {
                const auto nodeId = binding.id;
                const auto reference = binding.reference;
                if (const auto status = query_detail::interruptionStatus(options.execution);
                    status != PathStatus::success)
                    return status;
                const btsGroundQueryMeshTile* tile{};
                const btsGroundQueryPoly* polygon{};
                if (btsGroundQueryStatusFailed(
                        mesh.getTileAndPolyByRef(reference, &tile, &polygon)))
                    return PathStatus::invalidRequest;
                const auto from = center(*tile, *polygon);
                for (auto link = polygon->firstLink; link != BTS_GROUND_QUERY_NULL_LINK;
                     link = tile->links[link].next) {
                    if (link >= static_cast<unsigned int>(tile->header->maxLinkCount))
                        return PathStatus::invalidRequest;
                    const auto next = tile->links[link].ref;
                    const auto nextId = nodeForReference(next);
                    if (!nextId)
                        continue;
                    const btsGroundQueryMeshTile* nextTile{};
                    const btsGroundQueryPoly* nextPolygon{};
                    if (btsGroundQueryStatusFailed(
                            mesh.getTileAndPolyByRef(next, &nextTile, &nextPolygon)))
                        continue;
                    const auto to = center(*nextTile, *nextPolygon);
                    float left[3]{}, right[3]{};
                    unsigned char fromType{}, toType{};
                    if (btsGroundQueryStatusFailed(
                            query->getPortalPoints(reference, next, left, right, fromType, toType)))
                        continue;
                    const auto middle = (fromGround(left) + fromGround(right)) * .5F;
                    const auto a = toGround(from), b = toGround(middle), c = toGround(to);
                    auto value =
                        RouteCostContext::cost(
                            &costs, a.data(), b.data(), reference, polygon, distance(from, middle))
                        + RouteCostContext::cost(
                            &costs, b.data(), c.data(), next, nextPolygon, distance(middle, to))
                        + options.traversal.fixedTraversalCost
                        + (fromType == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
                               ? options.traversal.actionWeight
                               : 0.F);
                    if (host) {
                        auto context = costs.context;
                        context.from = from;
                        context.to = to;
                        context.fromReference = reference;
                        context.toReference = next;
                        if (!host->allows(context))
                            continue;
                        value = host->evaluate(context, QueryPolicyOperation::traversalCost, value);
                    }
                    if (!std::isfinite(value) || value < 0)
                        continue;
                    if (portals_.size() == limits.maximumPortals)
                        return PathStatus::budgetExceeded;
                    portals_.push_back({nodeId, *nextId, from, to, value, 0});
                }
            }
            std::ranges::sort(portals_, {}, edgeKey);
            const auto duplicates = std::ranges::unique(portals_, {}, edgeKey);
            portals_.erase(duplicates.begin(), duplicates.end());
            return nodes_.empty() ? PathStatus::noPath : PathStatus::success;
        }

        std::optional<NavigationTopologyNodeId>
        project(Vec3 point, const QueryOptions& options) const override {
            if (!compatible(options) || !point.finite())
                return {};
            detail::QueryScratch scratch(
                *state_->query,
                *state_->mesh,
                state_->queryInUse,
                options.execution.memoryBudget ? options.execution.memoryBudget : owner_);
            if (!scratch.get())
                throw std::bad_alloc();
            const auto result = project(*scratch.get(), point);
            return result ? nodeForReference(result->first) : std::nullopt;
        }

        PathResult materialize(Vec3 start,
                               Vec3 goal,
                               const NavigationRoute& route,
                               std::size_t expanded,
                               const QueryOptions& options) const override {
            if (!compatible(options) || !route.valid() || !start.finite() || !goal.finite())
                return {PathStatus::invalidRequest, {}, "invalid retained ground materialization"};
            query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                           &options.execution);
            if (invocation.failed())
                return invocation.finish({});
            auto result = materializeImpl(start,
                                          goal,
                                          route,
                                          expanded,
                                          options,
                                          options.policies.generic ? &invocation : nullptr);
            return invocation.validatePath(
                std::move(result), {navigation_domains::ground, state_->source, state_->source});
        }

    private:
        struct Binding {
            NavigationTopologyNodeId id;
            btsGroundQueryPolyRef reference;
        };
        std::optional<NavigationTopologyNodeId> nodeForReference(btsGroundQueryPolyRef ref) const {
            const auto found = std::ranges::lower_bound(references_, ref, {}, &Binding::reference);
            return found != references_.end() && found->reference == ref ? std::optional{found->id}
                                                                         : std::nullopt;
        }
        static NavigationTopologyNodeId identity(const btsGroundQueryNavMesh& mesh,
                                                 const btsGroundQueryMeshTile& tile,
                                                 const btsGroundQueryPoly& polygon,
                                                 btsGroundQueryPolyRef reference) {
            std::array<std::array<float, 3>, BTS_GROUND_QUERY_VERTS_PER_POLYGON> vertices{};
            for (unsigned int i = 0; i < polygon.vertCount; ++i) {
                const auto* p = tile.verts + static_cast<std::size_t>(polygon.verts[i]) * 3U;
                vertices[i] = {p[0], p[1], p[2]};
            }
            std::sort(vertices.begin(), vertices.begin() + polygon.vertCount);
            std::uint64_t hash = foundation_detail::mixHash64(polygon.getType());
            const auto append = [&](std::uint64_t value) {
                hash = foundation_detail::mixHash64(hash ^ value);
            };
            append(polygon.flags);
            append(polygon.getArea());
            append(polygon.vertCount);
            if (const auto* link = mesh.getOffMeshConnectionByRef(reference))
                append(link->flags);
            for (unsigned int i = 0; i < polygon.vertCount; ++i)
                for (float value : vertices[i])
                    append(value == 0 ? 0 : std::bit_cast<std::uint32_t>(value));
            // Detect collisions before publication instead of aliasing unrelated cells.
            return hash == 0 ? 1 : hash;
        }
        static Vec3 center(const btsGroundQueryMeshTile& tile, const btsGroundQueryPoly& polygon) {
            Vec3 result{};
            for (unsigned int i = 0; i < polygon.vertCount; ++i)
                result = result
                         + fromGround(tile.verts + static_cast<std::size_t>(polygon.verts[i]) * 3U);
            return result / static_cast<float>(polygon.vertCount);
        }
        bool compatible(const QueryOptions& options) const {
            return options.pathPolicy() == policy_ && options.policies == custom_;
        }
        std::optional<std::pair<btsGroundQueryPolyRef, std::array<float, 3>>>
        project(btsGroundQueryNavMeshQuery& query, Vec3 point) const {
            const auto input = toGround(point),
                       extent = detail::projectionExtents(state_->settings);
            btsGroundQueryQueryFilter filter;
            filter.setIncludeFlags(1);
            filter.setExcludeFlags(0);
            btsGroundQueryPolyRef ref{};
            std::array<float, 3> nearest{};
            if (btsGroundQueryStatusFailed(query.findNearestPoly(
                    input.data(), extent.data(), &filter, &ref, nearest.data()))
                || !ref)
                return {};
            return std::pair{ref, nearest};
        }
        PathResult materializeImpl(Vec3 start,
                                   Vec3 goal,
                                   const NavigationRoute& route,
                                   std::size_t expanded,
                                   const QueryOptions& options,
                                   query_detail::QueryPolicyInvocation* host) const {
            if (route.nodes.size() > state_->settings.maximumPathPolygons)
                return {PathStatus::budgetExceeded, {}, "retained ground corridor budget exceeded"};
            for (const auto& edge : route.portals) {
                const auto found = std::ranges::lower_bound(portals_, edgeKey(edge), {}, edgeKey);
                if (found == portals_.end() || edgeKey(*found) != edgeKey(edge)
                    || found->exit != edge.exit || found->entry != edge.entry
                    || found->traversalCost != edge.traversalCost)
                    return {PathStatus::invalidRequest, {}, "uncertified retained ground edge"};
            }
            detail::QueryScratch scratch(
                *state_->query,
                *state_->mesh,
                state_->queryInUse,
                options.execution.memoryBudget ? options.execution.memoryBudget : owner_);
            auto* query = scratch.get();
            if (!query)
                return {PathStatus::budgetExceeded, {}, "retained ground query scratch denied"};
            const auto from = project(*query, start), to = project(*query, goal);
            if (!from || !to || nodeForReference(from->first) != route.nodes.front()
                || nodeForReference(to->first) != route.nodes.back())
                return {PathStatus::noPath, {}, "retained ground endpoints cannot be projected"};
            foundation_detail::BudgetVector<btsGroundQueryPolyRef> corridor(memory_.get());
            for (auto node : route.nodes) {
                const auto binding = std::ranges::lower_bound(bindings_, node, {}, &Binding::id);
                if (binding == bindings_.end() || binding->id != node)
                    return {PathStatus::invalidRequest, {}, "unknown retained ground polygon"};
                corridor.push_back(binding->reference);
            }
            btsGroundQueryQueryFilter filter;
            filter.setIncludeFlags(1);
            filter.setExcludeFlags(0);
            const bool weighted = options.traversal.clearanceWeight > 0
                                  || options.traversal.slopeWeight > 0
                                  || options.traversal.fixedTraversalCost > 0
                                  || options.traversal.actionWeight > 0 || options.policies.generic;
            std::optional<float> cost = weighted && !route.portals.empty()
                                            ? std::optional{route.estimatedCost}
                                            : std::nullopt;
            if (weighted && route.portals.empty()) {
                RouteCostContext context(options.traversal, state_->settings.agentRadius);
                if (btsGroundQueryStatusFailed(context.clearance.init(state_->mesh, 128)))
                    return {
                        PathStatus::budgetExceeded, {}, "ground preference scratch unavailable"};
                context.wallFilter = filter;
                context.host = host;
                context.context = {navigation_domains::ground, state_->source, state_->source};
                const btsGroundQueryMeshTile* tile{};
                const btsGroundQueryPoly* polygon{};
                if (btsGroundQueryStatusFailed(
                        state_->mesh->getTileAndPolyByRef(from->first, &tile, &polygon)))
                    return {PathStatus::invalidRequest, {}, "unknown retained ground endpoint"};
                cost = RouteCostContext::cost(
                    &context,
                    from->second.data(),
                    to->second.data(),
                    from->first,
                    polygon,
                    distance(fromGround(from->second.data()), fromGround(to->second.data())));
                if (!std::isfinite(*cost) || *cost < 0)
                    return {PathStatus::noPath, {}, "ground endpoint cost refused"};
            }
            detail::CorridorQuery request{*state_->mesh,
                                          *query,
                                          state_->settings,
                                          state_->source,
                                          corridor,
                                          from->first,
                                          to->first,
                                          from->second,
                                          to->second,
                                          options,
                                          filter,
                                          false,
                                          cost};
            GroundPathExtractionFailure failure{};
            auto result = detail::materializeCorridor(request, nullptr, failure);
            result.path.expandedNodes = expanded;
            return result;
        }
        std::shared_ptr<GroundNavigationProvider::Implementation> state_;
        std::shared_ptr<RetainedMemoryBudget> owner_, budget_;
        std::unique_ptr<foundation_detail::BudgetMemoryResource> memory_;
        foundation_detail::BudgetVector<NavigationConnectivityNode> nodes_;
        foundation_detail::BudgetVector<NavigationPortal> portals_;
        foundation_detail::BudgetVector<Binding> bindings_, references_;
        QueryPathPolicy policy_;
        QueryPolicySet custom_;
    };

    static NavigationProviderGraphCapture capture(const GroundNavigationProvider& source,
                                                  const QueryOptions& options,
                                                  const NavigationIncrementalSettings& limits) {
        if (!source.valid() || !options.valid() || !limits.valid() || options.search.allowPartial
            || options.execution.observer
            || options.traversal.agentRadius > source.implementation_->settings.agentRadius
            || query_detail::unsupportedRequestedFeatures(source.queryCapabilities(), options)
            || (options.search.algorithm != SearchAlgorithm::aStar
                && options.search.algorithm != SearchAlgorithm::dijkstra))
            return {
                PathStatus::invalidRequest, {}, "unsupported retained ground query configuration"};
        query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                       &options.execution);
        if (invocation.failed() || invocation.uses(QueryPolicyOperation::heuristic))
            return {PathStatus::invalidRequest,
                    {},
                    "retained ground solver requires its own admissible heuristic"};
        auto graph = std::make_shared<Graph>(source, options);
        auto result = invocation.finish(
            {graph->build(options, limits, options.policies.generic ? &invocation : nullptr),
             {},
             {}});
        return {result.status,
                result.status == PathStatus::success ? std::move(graph) : nullptr,
                result.status == PathStatus::success ? ""
                                                     : "retained ground graph capture refused"};
    }
};
} // namespace beyond_the_stars::ground::routing_detail

namespace beyond_the_stars {
NavigationProviderGraphCapture GroundNavigationProvider::captureRoutingGraph(
    const QueryOptions& options, const NavigationIncrementalSettings& limits) const try {
    return ground::routing_detail::GraphAccess::capture(*this, options, limits);
} catch (const std::bad_alloc&) {
    return {PathStatus::budgetExceeded, {}, "fine ground graph allocation refused"};
}
} // namespace beyond_the_stars
