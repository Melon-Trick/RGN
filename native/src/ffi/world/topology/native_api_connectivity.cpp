#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/topology/native_api_topology_internal.h>
#include <beyond_the_stars/ffi/world/topology/native_portal.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/world/topology/navigation_connectivity_graph.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_create(BtsNavigationConnectivityGraph** out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null topology output");
    *out = nullptr;
    return protect([&] {
        auto result = std::make_unique<BtsNavigationConnectivityGraph>();
        result->value = std::make_shared<RetainedValue<NavigationConnectivityGraph>>();
        *out = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_connectivity_destroy(BtsNavigationConnectivityGraph* graph) {
    delete graph;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_connectivity_rebuild(
    BtsNavigationConnectivityGraph* graph, const BtsNavigationConnectivityInput* input) {
    if (!validStructure(input, sizeof(*input)) || input->mode > BTS_CONNECTIVITY_WEIGHTED
        || !validBuffer(input->nodes, input->node_count)
        || !validBuffer(input->portals, input->portal_count)
        || (input->mode == 0 && (input->portal_count || input->portals))
        || (input->mode != BTS_CONNECTIVITY_GEOMETRIC && input->maximum_connection_gap != 0))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid connectivity input");
    return ownedOperation(graph, [&](auto& value) -> BtsNavigationStatus {
        std::vector<NavigationConnectivityNode> nodes;
        nodes.reserve(static_cast<std::size_t>(input->node_count));
        for (const auto& item :
             std::span(input->nodes, static_cast<std::size_t>(input->node_count)))
            nodes.push_back({item.id, {convert(item.bounds.min), convert(item.bounds.max)}});
        bool accepted{};
        if (input->mode == 0)
            accepted = value.rebuild(nodes, input->maximum_connection_gap);
        else {
            std::vector<NavigationPortal> portals;
            portals.reserve(static_cast<std::size_t>(input->portal_count));
            for (const auto& item :
                 std::span(input->portals, static_cast<std::size_t>(input->portal_count))) {
                if (item.reserved)
                    return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid portal reserved field");
                portals.push_back(nativePortal(item));
            }
            accepted = value.rebuild(nodes,
                                     portals,
                                     input->mode == BTS_CONNECTIVITY_WEIGHTED
                                         ? ConnectivityCostMode::explicitCost
                                         : ConnectivityCostMode::geometric);
        }
        return accepted ? BTS_NAVIGATION_SUCCESS
                        : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "connectivity rebuild rejected");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_clear(BtsNavigationConnectivityGraph* graph) {
    return ownedOperation(graph, [](auto& value) {
        value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_connectivity_get_info(
    const BtsNavigationConnectivityGraph* graph, BtsNavigationTopologyInfo* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid topology info");
    return ownedOperation(graph, [&](auto& value) {
        const auto info = value.info();
        *out = {sizeof(*out), 1, info.nodeCount, info.portalCount, info.generation};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_copy_nodes(const BtsNavigationConnectivityGraph* graph,
                                       uint64_t first,
                                       uint64_t count,
                                       BtsNavigationTopologyNode* out) {
    return ownedOperation(graph, [&](auto& value) {
        const auto nodes = value.nodes();
        return copyRange(std::span(nodes), first, count, out, [](const auto& n) {
            return BtsNavigationTopologyNode{n.id, {convert(n.bounds.min), convert(n.bounds.max)}};
        });
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_copy_portals(const BtsNavigationConnectivityGraph* graph,
                                         uint64_t first,
                                         uint64_t count,
                                         BtsNavigationTopologyPortal* out) {
    return ownedOperation(graph, [&](auto& value) {
        const auto portals = value.portals();
        return copyRange(
            std::span(portals), first, count, out, hostPortal<BtsNavigationTopologyPortal>);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_route_nodes(const BtsNavigationConnectivityGraph* graph,
                                        uint64_t start,
                                        uint64_t goal,
                                        BtsNavigationCoarseRoute** out) {
    if (out)
        *out = nullptr;
    if (!start || !goal)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid topology node");
    return ownedOperation(graph, [&](auto& value) {
        return routeResult(out, [&] { return value.route(start, goal); });
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_connectivity_route_points(const BtsNavigationConnectivityGraph* graph,
                                         const BtsVec3* start,
                                         const BtsVec3* goal,
                                         BtsNavigationCoarseRoute** out) {
    if (out)
        *out = nullptr;
    if (!endpoints(start, goal))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid route endpoints");
    return ownedOperation(graph, [&](auto& value) {
        return routeResult(out, [&] { return value.route(convert(*start), convert(*goal)); });
    });
}
void BTS_NATIVE_CALL bts_navigation_coarse_route_destroy(BtsNavigationCoarseRoute* route) {
    delete route;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_coarse_route_get_info(
    const BtsNavigationCoarseRoute* route, BtsNavigationCoarseRouteInfo* out) {
    if (!route || !validStructure(out, sizeof(*out)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid route info");
    const auto& value = route->value;
    *out = {sizeof(*out),
            1,
            value.nodes.size(),
            value.portals.size(),
            value.topologyGeneration,
            value.estimatedCost,
            0};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_coarse_route_copy_nodes(
    const BtsNavigationCoarseRoute* route, uint64_t first, uint64_t count, uint64_t* out) {
    if (!route)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null route");
    return copyRange(
        std::span(route->value.nodes), first, count, out, [](auto node) { return node; });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_coarse_route_copy_portals(const BtsNavigationCoarseRoute* route,
                                         uint64_t first,
                                         uint64_t count,
                                         BtsNavigationTopologyPortal* out) {
    if (!route)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null route");
    return copyRange(std::span(route->value.portals),
                     first,
                     count,
                     out,
                     hostPortal<BtsNavigationTopologyPortal>);
}
}
