#include <beyond_the_stars/engine/configuration/surface_streaming_setup.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/plugin_api.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <utility>

#include "residency_api_contract.h"

namespace {
void check(bool accepted, const char* message) {
    if (!accepted)
        throw std::runtime_error(message);
}
constexpr std::array<BtsTriangle, 2> floorMesh{
    {{{0, 0, 0}, {8, 0, 0}, {8, 8, 0}}, {{0, 0, 0}, {8, 8, 0}, {0, 8, 0}}}};
struct Host {
    BtsSurfaceStreaming* stream{};
    int retained{}, released{}, mode{}, calls{};
    bool reentrantRejected{}, budgetRejected{};
};
void retain(void* data) {
    ++static_cast<Host*>(data)->retained;
}
void release(void* data) {
    ++static_cast<Host*>(data)->released;
}
BtsNavigationStatus load(void* data, BtsSurfaceLoadRequest* request) {
    auto& host = *static_cast<Host*>(data);
    ++host.calls;
    host.reentrantRejected = bts_surface_streaming_clear(host.stream) == BTS_NAVIGATION_NOT_READY;
    if (host.mode == 1)
        return BTS_NAVIGATION_BUILD_FAILED;
    if (host.mode == 4) {
        const auto rejected = bts_surface_load_complete(request, nullptr, 100001);
        host.budgetRejected = rejected == BTS_NAVIGATION_BUDGET_EXCEEDED;
        return rejected;
    }
    const auto result = bts_surface_load_complete(request, floorMesh.data(), floorMesh.size());
    if (host.mode == 2)
        (void)bts_surface_load_complete(request, floorMesh.data(), floorMesh.size());
    if (host.mode == 3) {
        bts_surface_streaming_destroy(host.stream);
        host.stream = nullptr;
    }
    return result;
}
void run() {
    const auto configured = beyond_the_stars::surfaceStreamingSettings([](auto& setup) {
        setup.maximumLoadedTiles(3).memoryBudgetBytes(192).transitions([](auto& transition) {
            transition.maximumGap(0.1F)
                .endpointInset(0.01F)
                .baseTraversalCost(2)
                .costPerUnit(3)
                .maximumProviderPairs(4)
                .maximumGeneratedTransitions(5)
                .action(beyond_the_stars::NavAction::fromValue(17))
                .bidirectional(false)
                .validateEndpoints(false)
                .requireMatchingDomains(false);
        });
    });
    check(configured.valid() && configured.maximumLoadedTiles == 3
              && configured.memoryBudgetBytes == 192 && configured.transitions.action.value() == 17
              && !configured.transitions.bidirectional && !configured.transitions.validateEndpoints
              && !configured.transitions.requireMatchingDomains
              && configured.transitions.maximumGeneratedTransitions == 5
              && configured.transitions.maximumProviderPairs == 4
              && configured.transitions.maximumGap == 0.1F
              && configured.transitions.endpointInset == 0.01F
              && configured.transitions.baseTraversalCost == 2
              && configured.transitions.costPerUnit == 3,
          "native fluent policy");
    Host host;
    BtsSurfaceStreamingSettings settings = BTS_SURFACE_STREAMING_SETTINGS_INIT;
    settings.maximum_loaded_tiles = 1;
    settings.memory_budget_bytes = 128;
    auto invalid = settings;
    invalid.transitions.bidirectional = 2;
    check(bts_surface_streaming_create(&invalid, &host.stream) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !host.stream,
          "invalid transition bool");
    check(bts_surface_streaming_create(&settings, &host.stream) == BTS_NAVIGATION_SUCCESS,
          "create");
    verifyResidencyApi(host.stream,
                       bts_surface_streaming_residency,
                       bts_surface_streaming_residency_hint,
                       bts_surface_streaming_invoker_velocity);
    BtsSurfaceTileSettings tile = BTS_SURFACE_TILE_SETTINGS_INIT;
    tile.id = 1;
    tile.bounds = {{0, 0, 0}, {8, 8, 0}};
    tile.estimated_bytes = 64;
    tile.user_data = &host;
    tile.load = load;
    tile.retain = retain;
    tile.release = release;
    check(bts_surface_streaming_register(host.stream, &tile) == BTS_NAVIGATION_SUCCESS
              && host.retained == 1,
          "register ownership");
    check(bts_surface_streaming_register(host.stream, &tile) == BTS_NAVIGATION_INVALID_ARGUMENT
              && host.retained == host.released + 1,
          "duplicate releases callback");
    BtsNavigationStreamingInvoker invoker{0, {4, 4, 0}, 1, 2, 0};
    check(bts_surface_streaming_add_invoker(host.stream, &invoker, &invoker.id)
              == BTS_NAVIGATION_SUCCESS,
          "invoker");
    uint64_t failures{};
    for (int mode : {1, 2, 4}) {
        ++failures;
        host.mode = mode;
        check(bts_surface_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS,
              "per-tile failure accounting");
        BtsSurfaceStreamingStats stats = BTS_SURFACE_STREAMING_STATS_INIT;
        check(bts_surface_streaming_stats(host.stream, &stats) == BTS_NAVIGATION_SUCCESS
                  && stats.failed_build_count == failures && stats.loaded_tiles == 0,
              "failed completion counted");
    }
    check(host.budgetRejected, "triangle budget before copy");
    host.mode = 0;
    check(bts_surface_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS
              && host.reentrantRejected,
          "load and reentrant refusal");
    BtsNavigationProvider* retained{};
    check(bts_surface_streaming_tile(host.stream, 1, &retained) == BTS_NAVIGATION_SUCCESS,
          "retained tile");
    BtsPluginVolumeView unavailable{};
    unavailable.struct_size = sizeof(unavailable);
    unavailable.struct_version = BTS_PLUGIN_STRUCT_VERSION_1;
    check(bts_navigation_provider_volume_view(retained, &unavailable)
              == BTS_NAVIGATION_NOT_SUPPORTED,
          "Surface must not masquerade as voxels");
    BtsSurfaceProjection projection = BTS_SURFACE_PROJECTION_INIT;
    BtsVec3 point{3, 3, 0.5F};
    check(bts_surface_streaming_project(host.stream, &point, &projection) == BTS_NAVIGATION_SUCCESS
              && projection.found && std::abs(projection.distance - 0.5F) < 0.001F,
          "projection");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1, 1, 0};
    query.goal = {7, 7, 0};
    query.agent_radius = 0;
    query.smoothing_subdivisions = 0;
    for (int direction = 0; direction < 2; ++direction) {
        BtsNavigationPath* path{};
        check(bts_surface_streaming_find_path(host.stream, &query, &path) == BTS_NAVIGATION_SUCCESS,
              "bidirectional path");
        bts_navigation_path_destroy(path);
        std::swap(query.start, query.goal);
    }
    query.agent_radius = 0.4F;
    BtsNavigationPath* rejected{};
    check(bts_surface_streaming_find_path(host.stream, &query, &rejected) != BTS_NAVIGATION_SUCCESS
              && !rejected,
          "unsupported body refused");
    query.agent_radius = 0;
    check(bts_surface_streaming_rebuild(host.stream, 1, nullptr, 0) == BTS_NAVIGATION_BUILD_FAILED,
          "empty rebuild rejected");
    auto raised = floorMesh;
    for (auto& triangle : raised) {
        triangle.a.z = 1;
        triangle.b.z = 1;
        triangle.c.z = 1;
    }
    check(bts_surface_streaming_rebuild(host.stream, 1, raised.data(), raised.size())
              == BTS_NAVIGATION_SUCCESS,
          "edited tile");
    check(bts_surface_streaming_project(host.stream, &point, &projection) == BTS_NAVIGATION_SUCCESS
              && projection.position.z == 1,
          "new projection");
    invoker.position = {9, 4, 0};
    check(bts_surface_streaming_update_invoker(host.stream, &invoker) == BTS_NAVIGATION_SUCCESS
              && bts_surface_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS,
          "hysteresis");
    BtsSurfaceStreamingStats stats = BTS_SURFACE_STREAMING_STATS_INIT;
    check(bts_surface_streaming_stats(host.stream, &stats) == BTS_NAVIGATION_SUCCESS
              && stats.loaded_tiles == 1 && stats.rebuild_count == 1,
          "resident rebuilt tile");
    check(bts_surface_streaming_remove_invoker(host.stream, invoker.id) == BTS_NAVIGATION_SUCCESS
              && bts_surface_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS,
          "unload");
    check(bts_surface_streaming_stats(host.stream, &stats) == BTS_NAVIGATION_SUCCESS
              && stats.loaded_tiles == 0,
          "empty residency");
    check(bts_surface_streaming_unregister(host.stream, 1) == BTS_NAVIGATION_SUCCESS
              && host.retained == host.released,
          "release callback");
    bts_surface_streaming_destroy(host.stream);
    BtsNavigationPath* historical{};
    check(bts_navigation_provider_find_path(retained, &query, &historical)
              == BTS_NAVIGATION_SUCCESS,
          "retained provider after rebuild/unload/close");
    bts_navigation_path_destroy(historical);
    bts_navigation_provider_destroy(retained);
    // Native destruction from a callback must not destroy the active operation.
    check(bts_surface_streaming_create(&settings, &host.stream) == BTS_NAVIGATION_SUCCESS,
          "recreate");
    check(bts_surface_streaming_register(host.stream, &tile) == BTS_NAVIGATION_SUCCESS,
          "reregister");
    invoker.id = 0;
    invoker.position = {4, 4, 0};
    check(bts_surface_streaming_add_invoker(host.stream, &invoker, &invoker.id)
              == BTS_NAVIGATION_SUCCESS,
          "readd");
    host.mode = 3;
    check(bts_surface_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS && !host.stream
              && host.retained == host.released,
          "operation retains destroyed owner");
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Surface streaming ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
