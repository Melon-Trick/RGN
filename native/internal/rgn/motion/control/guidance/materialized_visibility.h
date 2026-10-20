#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/guidance/stationary_preparation.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/planning/incremental/route_execution.h>
#include <rgn/world/topology/connectivity_snapshot.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>

namespace rgn::guidance_detail {
using foundation_detail::SharedBudgetAllocator;
struct EndpointConnectivity {
    bool source{}, target{};
};
inline EndpointConnectivity appendArcs(const NavigationStationaryGroundQuery& query,
                                       Geometry& geometry,
                                       const Nodes& nodes,
                                       SharedBudgetVector<NavigationPortal>& arcs,
                                       std::size_t oldCount) {
    EndpointConnectivity connected;
    // V existing+new vertices, N newly added: examine exactly old/new and new/new
    // pairs in O(V+V*N) traversal/chord attempts, instead of rebuilding O(V^2) old work. With
    // oldCount=0 this preserves the historical pair order. Old nodes/arcs survive
    // under the SAME ledger and cumulative checks; no checks are refunded.
    // Endpoint flags cost O(1) per accepted pair/O(1) scratch, avoiding another
    // O(E) adjacency scan. Each chord still owns O(B) body visits and terrain
    // callbacks; vector allocation, graph capture/search and reclamation are separate.
    for (std::size_t a = 0; a < nodes.size(); ++a)
        for (std::size_t b = std::max(a + 1, oldCount); b < nodes.size(); ++b) {
            const auto from = nodes[a].bounds.min, to = nodes[b].bounds.min;
            if (!geometry.chord(from, to))
                continue;
            if (arcs.size() > query.routing.maximumPortals
                || query.routing.maximumPortals - arcs.size() < 2)
                throw Refusal{PathStatus::budgetExceeded};
            const auto cost = distance(from, to);
            if (!std::isfinite(cost))
                throw Refusal{PathStatus::budgetExceeded};
            arcs.push_back({nodes[a].id, nodes[b].id, from, to, cost, 0});
            arcs.push_back({nodes[b].id, nodes[a].id, to, from, cost, 0});
            connected.source |= nodes[a].id == sourceNode || nodes[b].id == sourceNode;
            connected.target |= nodes[a].id == targetNode || nodes[b].id == targetNode;
        }
    return connected;
}
inline void connectEndpoints(const NavigationStationaryGroundQuery& query,
                             Geometry& geometry,
                             Nodes& nodes,
                             SharedBudgetVector<NavigationPortal>& arcs) {
    const auto connected = appendArcs(query, geometry, nodes, arcs, 0);
    if (connected.source && connected.target)
        return;
    const auto oldCount = nodes.size();
    seedStationaryEndpoints(query, geometry, nodes);
    static_cast<void>(appendArcs(query, geometry, nodes, arcs, oldCount));
}
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult solveMaterialized(const NavigationStationaryGroundQuery& query,
                                                   Geometry& geometry,
                                                   Output& output,
                                                   bool includeNecks,
                                                   std::size_t& consumed) {
    SearchPhaseWork phase(consumed);
    const auto* ledger = query.routing.memoryBudget.get();
    Nodes nodes{SharedBudgetAllocator<NavigationConnectivityNode>(ledger)};
    seedStationaryNodes(query, geometry, nodes, includeNecks);
    SharedBudgetVector<NavigationPortal> arcs{
        SharedBudgetAllocator<NavigationPortal>(query.routing.memoryBudget.get())};
    connectEndpoints(query, geometry, nodes, arcs);
    auto graph = std::allocate_shared<NavigationConnectivityGraph>(
        SharedBudgetAllocator<NavigationConnectivityGraph>(ledger));
    if (!connectivity_detail::SnapshotAccess::rebuild(
            *graph, nodes, arcs, query.routing.memoryBudget))
        return {PathStatus::invalidRequest};
    // Drop duplicate E-arc input before search capture. Publication overlap was
    // already admitted; O(E) release/allocator costs are separate from this swap.
    SharedBudgetVector<NavigationPortal>{arcs.get_allocator()}.swap(arcs);
    std::optional<NavigationIncrementalRoutes> routes;
    routes.emplace(graph, query.routing);
    const auto refreshed =
        incremental_detail::RouteExecution::refresh(*routes, targetNode, query.execution);
    phase.current = routes->info().expandedNodes;
    if (refreshed != PathStatus::success)
        return {refreshed, 0, routes->info().expandedNodes};
    SharedBudgetVector<NavigationTopologyNodeId> ids(
        nodes.size(), 0, SharedBudgetAllocator<NavigationTopologyNodeId>(ledger));
    const auto route =
        incremental_detail::RouteExecution::writeNodes(*routes, sourceNode, ids, query.execution);
    phase.current = route.info.expandedNodes;
    // Retire E-arc graph/search ownership before admitting an owned P-point output.
    // O(E+V) reclamation/allocator costs are paid here, not claimed constant time.
    // Only O(V) nodes/IDs remain for the output view. Any retained backend cleanup
    // precedes the final source/control guard; no foreign work follows publication.
    routes.reset();
    graph.reset();
    return finishStationaryPreparation(
        {route.info.status, route.written, route.info.expandedNodes}, nodes, ids, geometry, output);
}
} // namespace rgn::guidance_detail
