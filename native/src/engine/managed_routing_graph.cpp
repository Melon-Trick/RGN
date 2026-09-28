#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h"
#include "beyond_the_stars/navigation/foundation/navigation_topology.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/i_navigation_provider.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "beyond_the_stars/world/topology/navigation_connectivity_graph.h"

namespace beyond_the_stars::engine_detail {
struct ManagedNavigationProvider::RoutingGraph final : NavigationProviderGraph {
    std::shared_ptr<const NavigationProviderGraph> source;
    std::shared_ptr<NavigationRetentionState> budget;
    RetainedMemoryBudget::Reservation reservation;
    float scale;
    std::vector<NavigationPortal> scaled;

    RoutingGraph(std::shared_ptr<const NavigationProviderGraph> graph,
                 std::shared_ptr<NavigationRetentionState> retained,
                 float costScale,
                 RetainedMemoryBudget::Reservation lease)
        : source(std::move(graph)), budget(std::move(retained)), reservation(std::move(lease)),
          scale(costScale), scaled(source->portals().begin(), source->portals().end()) {
        for (std::size_t index = 0; index < scaled.size(); ++index) {
            scaled[index].traversalCost *= scale;
            scaled[index].userData = index;
        }
    }
    std::span<const NavigationConnectivityNode> nodes() const noexcept override {
        return source->nodes();
    }
    std::span<const NavigationPortal> portals() const noexcept override {
        return scaled;
    }
    std::optional<NavigationTopologyNodeId> project(Vec3 point,
                                                    const QueryOptions& options) const override {
        return source->project(point, options);
    }
    PathResult materialize(Vec3 start,
                           Vec3 goal,
                           const NavigationRoute& route,
                           std::size_t expanded,
                           const QueryOptions& options) const override {
        auto original = route;
        original.estimatedCost = 0;
        for (auto& edge : original.portals) {
            if (edge.userData >= source->portals().size())
                return {PathStatus::invalidRequest, {}, "invalid managed fine edge"};
            const auto& captured = source->portals()[edge.userData];
            if (edge.from != captured.from || edge.to != captured.to)
                return {PathStatus::invalidRequest, {}, "mismatched managed fine edge"};
            edge = captured;
            original.estimatedCost += edge.traversalCost;
        }
        return finalizePath(source->materialize(start, goal, original, expanded, options),
                            scale,
                            *budget->retainedBudget);
    }
};

QueryCapabilities ManagedNavigationProvider::queryCapabilities() const noexcept {
    return provider_ ? provider_->queryCapabilities() : QueryCapabilities{};
}
NavigationProviderGraphCapture
ManagedNavigationProvider::captureRoutingGraph(const QueryOptions& options,
                                               const NavigationIncrementalSettings& limits) const {
    if (!options.valid())
        return {PathStatus::invalidRequest, {}, "invalid managed fine query"};
    if (!valid() || !compatible(options))
        return {PathStatus::noPath, {}, "agent is incompatible with this navigation LOD"};
    if (const auto status = query_detail::interruptionStatus(options.execution);
        status != PathStatus::success)
        return {status, {}, "managed fine query interrupted"};
    auto capture = provider_->captureRoutingGraph(options, limits);
    if (capture.status != PathStatus::success || !capture.graph)
        return capture;
    const auto count = capture.graph->portals().size();
    if (count > budget_->retainedBudget->maximum() / sizeof(NavigationPortal))
        return {PathStatus::budgetExceeded, {}, "managed fine graph budget exceeded"};
    auto lease = budget_->reserve(count * sizeof(NavigationPortal));
    if (!lease)
        return {PathStatus::budgetExceeded, {}, "managed fine graph budget exceeded"};
    capture.graph = std::make_shared<RoutingGraph>(
        std::move(capture.graph), budget_, policy_.traversalCostScale, std::move(*lease));
    return capture;
}
} // namespace beyond_the_stars::engine_detail
