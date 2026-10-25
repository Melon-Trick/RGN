#include <rgn/native_api.h>
#include <rgn/world/topology/navigation_connectivity_graph.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <stdint.h>
#include <vector>

namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
template <class T>
T descriptor() {
    T result{};
    result.struct_size = sizeof(T);
    result.struct_version = 1;
    return result;
}
void run() {
    RgnNavigationConnectivityGraph* graph{};
    check(rgn_navigation_connectivity_create(&graph) == 0, "create graph");
    const RgnNavigationTopologyNode nodes[]{
        {1, {{0, 0, 0}, {4, 4, 4}}}, {2, {{4, 0, 0}, {8, 4, 4}}}, {3, {{8, 0, 0}, {12, 4, 4}}}};
    auto input = descriptor<RgnNavigationConnectivityInput>();
    input.node_count = 3;
    input.nodes = nodes;
    check(rgn_navigation_connectivity_rebuild(graph, &input) == 0, "geometric adjacency");
    auto info = descriptor<RgnNavigationTopologyInfo>();
    check(rgn_navigation_connectivity_get_info(graph, &info) == 0 && info.node_count == 3
              && info.portal_count == 4,
          "counts");
    std::vector<RgnNavigationTopologyPortal> copied(info.portal_count);
    check(rgn_navigation_connectivity_copy_portals(graph, 0, copied.size(), copied.data()) == 0,
          "portal copy");
    RgnNavigationTopologyNode sentinel{999, {}};
    check(rgn_navigation_connectivity_copy_nodes(graph, 2, 2, &sentinel) != 0 && sentinel.id == 999,
          "short range unchanged");
    check(rgn_navigation_connectivity_copy_nodes(
              graph, std::numeric_limits<uint64_t>::max(), 1, &sentinel)
              != 0,
          "overflow range rejected");
    const std::vector<rgn::NavigationConnectivityNode> nativeNodes{
        {1, {{0, 0, 0}, {4, 4, 4}}}, {2, {{4, 0, 0}, {8, 4, 4}}}, {3, {{8, 0, 0}, {12, 4, 4}}}};
    rgn::NavigationConnectivityGraph native;
    check(native.rebuild(nativeNodes), "native graph");
    check(native.info().nodeCount == 3 && native.info().portalCount == 4, "native counts");
    for (const bool reverse : {false, true}) {
        const uint64_t start = reverse ? 3 : 1, goal = reverse ? 1 : 3;
        auto expected = native.route(start, goal);
        RgnNavigationCoarseRoute* route{};
        check(rgn_navigation_connectivity_route_nodes(graph, start, goal, &route) == 0,
              "route node IDs");
        auto routeInfo = descriptor<RgnNavigationCoarseRouteInfo>();
        check(rgn_navigation_coarse_route_get_info(route, &routeInfo) == 0, "route info");
        std::vector<uint64_t> ids(routeInfo.node_count);
        check(rgn_navigation_coarse_route_copy_nodes(route, 0, ids.size(), ids.data()) == 0
                  && ids == expected.nodes && routeInfo.estimated_cost == expected.estimatedCost,
              "native route parity both directions");
        std::vector<RgnNavigationTopologyPortal> portals(routeInfo.portal_count);
        check(rgn_navigation_coarse_route_copy_portals(route, 0, portals.size(), portals.data())
                  == 0,
              "route portals");
        for (std::size_t i = 0; i < portals.size(); i++)
            check(portals[i].from == expected.portals[i].from
                      && portals[i].to == expected.portals[i].to
                      && portals[i].entry.x == expected.portals[i].entry.x,
                  "portal parity");
        rgn_navigation_coarse_route_destroy(route);
    }
    RgnVec3 start{1, 1, 1}, goal{11, 1, 1};
    RgnNavigationCoarseRoute* retained{};
    check(rgn_navigation_connectivity_route_points(graph, &start, &goal, &retained) == 0,
          "route positions");
    auto before = info.generation;
    auto invalid = nodes[0];
    invalid.id = 0;
    input.nodes = &invalid;
    input.node_count = 1;
    check(rgn_navigation_connectivity_rebuild(graph, &input) != 0, "invalid graph rejected");
    check(rgn_navigation_connectivity_get_info(graph, &info) == 0 && info.generation == before
              && info.node_count == 3,
          "transactional rebuild");
    const RgnNavigationTopologyPortal explicitPortal{
        1, 3, {3, 2, 2}, {9, 2, 2}, 2, 0, std::numeric_limits<uint64_t>::max()};
    input.nodes = nodes;
    input.node_count = 3;
    input.mode = 1;
    input.portal_count = 1;
    input.portals = &explicitPortal;
    check(rgn_navigation_connectivity_rebuild(graph, &input) == 0, "explicit directed topology");
    RgnNavigationCoarseRoute* direct{};
    check(rgn_navigation_connectivity_route_nodes(graph, 1, 3, &direct) == 0, "direct route");
    RgnNavigationTopologyPortal payload{};
    check(rgn_navigation_coarse_route_copy_portals(direct, 0, 1, &payload) == 0
              && payload.user_data == std::numeric_limits<uint64_t>::max(),
          "opaque payload bits");
    rgn_navigation_coarse_route_destroy(direct);
    check(rgn_navigation_connectivity_route_nodes(graph, 3, 1, &direct) == RGN_NAVIGATION_NO_PATH
              && !direct,
          "directed refusal");
    check(rgn_navigation_connectivity_clear(graph) == 0, "clear graph");
    rgn_navigation_connectivity_destroy(graph);
    auto retainedInfo = descriptor<RgnNavigationCoarseRouteInfo>();
    check(rgn_navigation_coarse_route_get_info(retained, &retainedInfo) == 0
              && retainedInfo.node_count == 3 && retainedInfo.generation == before,
          "immutable retained route");
    rgn_navigation_coarse_route_destroy(retained);

    auto settings = descriptor<RgnNavigationStreamingSettings>();
    settings.maximum_loaded_chunks = 4;
    settings.memory_budget_bytes = 4096;
    RgnNavigationStreaming* stream{};
    check(rgn_navigation_streaming_create(&settings, &stream) == 0, "stream");
    for (const auto& node : nodes) {
        auto loader = descriptor<RgnNavigationChunkLoaderSettings>();
        loader.id = node.id;
        loader.bounds = node.bounds;
        loader.estimated_bytes = 1024;
        loader.load = [](void*, RgnNavigationChunkLoadRequest*) {
            return RgnNavigationStatus{RGN_NAVIGATION_BUILD_FAILED};
        };
        check(rgn_navigation_streaming_register_chunk(stream, &loader) == 0, "register descriptor");
    }
    check(rgn_navigation_streaming_route(stream, &start, &goal, &retained) == 0,
          "route unloaded descriptors");
    auto stats = descriptor<RgnNavigationStreamingStats>();
    check(rgn_navigation_streaming_get_stats(stream, &stats) == 0 && stats.load_count == 0
              && stats.failed_load_count == 0,
          "routing does not execute loaders");
    check(rgn_navigation_streaming_unregister_chunk(stream, 2) == 0, "remove bridge");
    check(rgn_navigation_streaming_route(stream, &start, &goal, &direct) == RGN_NAVIGATION_NO_PATH,
          "edited topology refusal");
    rgn_navigation_streaming_destroy(stream);
    check(rgn_navigation_coarse_route_get_info(retained, &retainedInfo) == 0
              && retainedInfo.node_count == 3,
          "route survives streaming owner");
    rgn_navigation_coarse_route_destroy(retained);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "connectivity API contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
