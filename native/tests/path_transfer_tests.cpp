
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Host {
    BtsNavigationPath* source{};
    int failure{};
};
void retain(void*) {}
void release(void*) {}
BtsPluginPathStatus forward(void* context, const BtsPluginPathRequest* request) {
    auto& host = *static_cast<Host*>(context);
    const auto status = bts_navigation_path_write_result(host.source, request);
    if (host.failure == 1)
        (void)bts_navigation_path_write_result(host.source, request);
    if (host.failure == 2) {
        BtsPathPoint point{};
        point.position = request->start;
        (void)request->writer.append(request->writer.context, &point);
    }
    if (host.failure == 3) {
        BtsPluginPathSummary summary{};
        request->writer.set_summary(request->writer.context, &summary);
    }
    if (host.failure == 4)
        (void)bts_navigation_path_write_result(nullptr, request);
    bts_navigation_path_destroy(host.source);
    host.source = nullptr;
    return status == BTS_NAVIGATION_SUCCESS ? BTS_PLUGIN_PATH_SUCCESS
                                            : BTS_PLUGIN_PATH_INVALID_REQUEST;
}
void run() {
    BtsNavigationVolumeCreateInfo info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&info, &volume) == BTS_NAVIGATION_SUCCESS, "volume");
    Host host;
    BtsPluginProviderDescriptor descriptor = BTS_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    descriptor.name = {"forward", 7};
    descriptor.domain = 1;
    descriptor.bounds = info.bounds;
    descriptor.user_data = &host;
    descriptor.plan = forward;
    BtsNavigationProviderSettings settings = BTS_NAVIGATION_PROVIDER_SETTINGS_INIT;
    settings.descriptor = &descriptor;
    settings.user_data = &host;
    settings.retain = retain;
    settings.release = release;
    BtsNavigationProvider* provider{};
    check(bts_navigation_provider_create(&settings, &provider) == BTS_NAVIGATION_SUCCESS,
          "provider");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    query.maximum_corridor_cells = 128;
    for (int mode = 0; mode < 5; ++mode) {
        host.failure = mode;
        check(bts_navigation_path_find(volume, &query, &host.source) == BTS_NAVIGATION_SUCCESS,
              "source path");
        auto& original = host.source->value;
        check(!original.topology.empty(), "test requires real topology");
        original.points.front().curvature = 0.125F;
        original.points.front().referenceFrame = 7;
        original.referenceFrameRevisions.push_back({7, 9, {}});
        original.discontinuities.push_back({23, 42, 0, 1});
        original.portalTraversals.push_back({{1, 2, {1, 1, 1}, {2, 2, 2}, 3, 99}, 1});
        original.postProcess.smoothingAttempts = 11;
        original.hierarchyLayer = 2;
        original.hierarchyExpandedNodes = 17;
        original.hierarchyFallback = true;
        const auto expected = original;
        BtsNavigationPath* output{};
        const auto status = bts_navigation_provider_find_path(provider, &query, &output);
        check(host.source == nullptr, "source must close during callback");
        if (mode) {
            check(status != BTS_NAVIGATION_SUCCESS && !output, "ignored writer failure published");
            continue;
        }
        check(status == BTS_NAVIGATION_SUCCESS && output, "forwarded path");
        const auto& result = output->value;
        check(result.topology.front().geometry.snapshot
                  == expected.topology.front().geometry.snapshot,
              "topology owner copied instead of retained");
        check(result.volumeRevisions == expected.volumeRevisions
                  && result.referenceFrameRevisions == expected.referenceFrameRevisions,
              "revision metadata lost");
        check(result.points.front().curvature == 0.125F
                  && result.points.front().referenceFrame == 7,
              "point metadata lost");
        check(result.discontinuities.size() == 1 && result.discontinuities.front().reference == 42,
              "discontinuity lost");
        check(result.portalTraversals.size() == 1
                  && result.portalTraversals.front().portal.userData == 99,
              "portal payload lost");
        check(result.postProcess.smoothingAttempts == 11 && result.hierarchyLayer == 2
                  && result.hierarchyExpandedNodes == 17 && result.hierarchyFallback,
              "work statistics lost");
        check(result.corridor.size() == expected.corridor.size() && result.cost == expected.cost,
              "corridor/cost lost");
        bts_navigation_path_destroy(output);
    }
    check(bts_navigation_path_write_result(nullptr, nullptr) == BTS_NAVIGATION_INVALID_ARGUMENT,
          "null request");
    host.failure = 0;
    BtsPluginPlannerDescriptor plannerDescriptor = BTS_PLUGIN_PLANNER_DESCRIPTOR_INIT;
    plannerDescriptor.name = {"forward", 7};
    plannerDescriptor.user_data = &host;
    plannerDescriptor.plan = forward;
    BtsNavigationPlannerSettings plannerSettings = BTS_NAVIGATION_PLANNER_SETTINGS_INIT;
    plannerSettings.descriptor = &plannerDescriptor;
    plannerSettings.user_data = &host;
    plannerSettings.retain = retain;
    plannerSettings.release = release;
    BtsNavigationPlanner* planner{};
    check(bts_navigation_planner_create(&plannerSettings, &planner) == BTS_NAVIGATION_SUCCESS,
          "planner");
    check(bts_navigation_path_find(volume, &query, &host.source) == BTS_NAVIGATION_SUCCESS,
          "old source");
    check(bts_navigation_volume_set_occupied(volume, 3, 3, 3, 1) == BTS_NAVIGATION_SUCCESS,
          "mutate generation");
    BtsNavigationPath* stale{};
    check(bts_navigation_planner_find_path(planner, volume, &query, &stale)
                  != BTS_NAVIGATION_SUCCESS
              && !stale,
          "complete path relabeled a stale generation");
    bts_navigation_planner_destroy(planner);
    bts_navigation_provider_destroy(provider);
    bts_navigation_volume_destroy(volume);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "complete path transfer passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
