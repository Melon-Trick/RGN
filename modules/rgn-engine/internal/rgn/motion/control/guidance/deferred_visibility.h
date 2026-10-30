#pragma once

#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/guidance/deferred_visibility_search.h>
#include <rgn/motion/control/guidance/stationary_preparation.h>

#include <cstddef>
#include <span>

namespace rgn::guidance_detail {
using foundation_detail::SharedBudgetAllocator;
inline void connectDeferredEndpoints(const NavigationStationaryGroundQuery& query,
                                     Geometry& geometry,
                                     Nodes& nodes) {
    // V current seeds/B bodies: at most 2(V-1) complete chord queries, O(V*B)
    // broad visits plus terrain callbacks, O(1) local storage. Stop after the
    // first connection per endpoint instead of building every graph edge merely
    // to decide augmentation. Seed geometry, quotas/stamps and later certificate
    // requirements remain identical; successful probes are conservatively paid
    // again if chosen by search (no credit refund or retained query cache).
    bool connected = true;
    for (std::size_t endpoint = 0; endpoint < 2; ++endpoint) {
        bool found{};
        for (std::size_t other = 0; other < nodes.size(); ++other)
            if (other != endpoint
                && geometry.chord(nodes[endpoint].bounds.min, nodes[other].bounds.min)) {
                found = true;
                break;
            }
        connected &= found;
    }
    if (!connected) {
        seedStationaryEndpoints(query, geometry, nodes);
    }
}
template <StationaryRouteOutput Output>
NavigationStationaryGroundResult solveDeferred(const NavigationStationaryGroundQuery& query,
                                               Geometry& geometry,
                                               Output& output,
                                               bool includeNecks,
                                               std::size_t& consumed) {
    SearchPhaseWork phase(consumed);
    const auto* ledger = query.routing.memoryBudget.get();
    Nodes nodes{SharedBudgetAllocator<NavigationConnectivityNode>(ledger)};
    seedStationaryNodes(query, geometry, nodes, includeNecks);
    connectDeferredEndpoints(query, geometry, nodes);
    SharedBudgetVector<NavigationTopologyNodeId> ids(
        nodes.size(), 0, SharedBudgetAllocator<NavigationTopologyNodeId>(ledger));
    const auto route = guidance_detail::solveDeferredVisibility(
        nodes, query.routing, ids, geometry, phase.current);
    // Graph and search storage have retired before owned-output admission.
    return finishStationaryPreparation(route, nodes, ids, geometry, output);
}
} // namespace rgn::guidance_detail
