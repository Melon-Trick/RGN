#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/world/topology/native_api_topology_internal.h>
#include <rgn/ffi/world/topology/native_portal.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_topology.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_create(RgnNavigationConnectivityGraph** out) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null topology output");
    *out = nullptr;
    return protect([&] {
        auto result = std::make_unique<RgnNavigationConnectivityGraph>();
        result->value = std::make_shared<RetainedValue<NavigationConnectivityGraph>>();
        *out = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_connectivity_destroy(RgnNavigationConnectivityGraph* graph) {
    delete graph;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_connectivity_rebuild(
    RgnNavigationConnectivityGraph* graph, const RgnNavigationConnectivityInput* input) {
    if (!validStructure(input, sizeof(*input)) || input->mode > RGN_CONNECTIVITY_WEIGHTED
        || !validBuffer(input->nodes, input->node_count)
        || !validBuffer(input->portals, input->portal_count)
        || (input->mode == 0 && (input->portal_count || input->portals))
        || (input->mode != RGN_CONNECTIVITY_GEOMETRIC && input->maximum_connection_gap != 0))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid connectivity input");
    return ownedOperation(graph, [&](auto& value) -> RgnNavigationStatus {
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
                    return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid portal reserved field");
                portals.push_back(nativePortal(item));
            }
            accepted = value.rebuild(nodes,
                                     portals,
                                     input->mode == RGN_CONNECTIVITY_WEIGHTED
                                         ? ConnectivityCostMode::explicitCost
                                         : ConnectivityCostMode::geometric);
        }
        return accepted ? RGN_NAVIGATION_SUCCESS
                        : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "connectivity rebuild rejected");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_clear(RgnNavigationConnectivityGraph* graph) {
    return ownedOperation(graph, [](auto& value) {
        value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_connectivity_get_info(
    const RgnNavigationConnectivityGraph* graph, RgnNavigationTopologyInfo* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid topology info");
    return ownedOperation(graph, [&](auto& value) {
        const auto info = value.info();
        *out = {sizeof(*out), 1, info.nodeCount, info.portalCount, info.generation};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_copy_nodes(const RgnNavigationConnectivityGraph* graph,
                                       uint64_t first,
                                       uint64_t count,
                                       RgnNavigationTopologyNode* out) {
    return ownedOperation(graph, [&](auto& value) {
        const auto nodes = value.nodes();
        return copyRange(std::span(nodes), first, count, out, [](const auto& n) {
            return RgnNavigationTopologyNode{n.id, {convert(n.bounds.min), convert(n.bounds.max)}};
        });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_copy_portals(const RgnNavigationConnectivityGraph* graph,
                                         uint64_t first,
                                         uint64_t count,
                                         RgnNavigationTopologyPortal* out) {
    return ownedOperation(graph, [&](auto& value) {
        const auto portals = value.portals();
        return copyRange(
            std::span(portals), first, count, out, hostPortal<RgnNavigationTopologyPortal>);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_route_nodes(const RgnNavigationConnectivityGraph* graph,
                                        uint64_t start,
                                        uint64_t goal,
                                        RgnNavigationCoarseRoute** out) {
    if (out)
        *out = nullptr;
    if (!start || !goal)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid topology node");
    return ownedOperation(graph, [&](auto& value) {
        return routeResult(out, [&] { return value.route(start, goal); });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_connectivity_route_points(const RgnNavigationConnectivityGraph* graph,
                                         const RgnVec3* start,
                                         const RgnVec3* goal,
                                         RgnNavigationCoarseRoute** out) {
    if (out)
        *out = nullptr;
    if (!endpoints(start, goal))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid route endpoints");
    return ownedOperation(graph, [&](auto& value) {
        return routeResult(out, [&] { return value.route(convert(*start), convert(*goal)); });
    });
}
void RGN_NATIVE_CALL rgn_navigation_coarse_route_destroy(RgnNavigationCoarseRoute* route) {
    delete route;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_coarse_route_get_info(
    const RgnNavigationCoarseRoute* route, RgnNavigationCoarseRouteInfo* out) {
    if (!route || !validStructure(out, sizeof(*out)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid route info");
    const auto& value = route->value;
    *out = {sizeof(*out),
            1,
            value.nodes.size(),
            value.portals.size(),
            value.topologyGeneration,
            value.estimatedCost,
            0};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_coarse_route_copy_nodes(
    const RgnNavigationCoarseRoute* route, uint64_t first, uint64_t count, uint64_t* out) {
    if (!route)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null route");
    return copyRange(
        std::span(route->value.nodes), first, count, out, [](auto node) { return node; });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_coarse_route_copy_portals(const RgnNavigationCoarseRoute* route,
                                         uint64_t first,
                                         uint64_t count,
                                         RgnNavigationTopologyPortal* out) {
    if (!route)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null route");
    return copyRange(std::span(route->value.portals),
                     first,
                     count,
                     out,
                     hostPortal<RgnNavigationTopologyPortal>);
}
}
