
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/volume_handles.h>    // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/plugin_api.h>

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
    RgnNavigationPath* source{};
    int failure{};
};
void retain(void*) {}
void release(void*) {}
RgnPluginPathStatus forward(void* context, const RgnPluginPathRequest* request) {
    auto& host = *static_cast<Host*>(context);
    const auto status = rgn_navigation_path_write_result(host.source, request);
    if (host.failure == 1)
        (void)rgn_navigation_path_write_result(host.source, request);
    if (host.failure == 2) {
        RgnPathPoint point{};
        point.position = request->start;
        (void)request->writer.append(request->writer.context, &point);
    }
    if (host.failure == 3) {
        RgnPluginPathSummary summary{};
        request->writer.set_summary(request->writer.context, &summary);
    }
    if (host.failure == 4)
        (void)rgn_navigation_path_write_result(nullptr, request);
    rgn_navigation_path_destroy(host.source);
    host.source = nullptr;
    return status == RGN_NAVIGATION_SUCCESS ? RGN_PLUGIN_PATH_SUCCESS
                                            : RGN_PLUGIN_PATH_INVALID_REQUEST;
}
void run() {
    RgnNavigationVolumeCreateInfo info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(&info, &volume) == RGN_NAVIGATION_SUCCESS, "volume");
    Host host;
    RgnPluginProviderDescriptor descriptor = RGN_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    descriptor.name = {"forward", 7};
    descriptor.domain = 1;
    descriptor.bounds = info.bounds;
    descriptor.user_data = &host;
    descriptor.plan = forward;
    RgnNavigationProviderSettings settings = RGN_NAVIGATION_PROVIDER_SETTINGS_INIT;
    settings.descriptor = &descriptor;
    settings.user_data = &host;
    settings.retain = retain;
    settings.release = release;
    RgnNavigationProvider* provider{};
    check(rgn_navigation_provider_create(&settings, &provider) == RGN_NAVIGATION_SUCCESS,
          "provider");
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    query.maximum_corridor_cells = 128;
    for (int mode = 0; mode < 5; ++mode) {
        host.failure = mode;
        check(rgn_navigation_path_find(volume, &query, &host.source) == RGN_NAVIGATION_SUCCESS,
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
        RgnNavigationPath* output{};
        const auto status = rgn_navigation_provider_find_path(provider, &query, &output);
        check(host.source == nullptr, "source must close during callback");
        if (mode) {
            check(status != RGN_NAVIGATION_SUCCESS && !output, "ignored writer failure published");
            continue;
        }
        check(status == RGN_NAVIGATION_SUCCESS && output, "forwarded path");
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
        rgn_navigation_path_destroy(output);
    }
    check(rgn_navigation_path_write_result(nullptr, nullptr) == RGN_NAVIGATION_INVALID_ARGUMENT,
          "null request");
    host.failure = 0;
    RgnPluginPlannerDescriptor plannerDescriptor = RGN_PLUGIN_PLANNER_DESCRIPTOR_INIT;
    plannerDescriptor.name = {"forward", 7};
    plannerDescriptor.user_data = &host;
    plannerDescriptor.plan = forward;
    RgnNavigationPlannerSettings plannerSettings = RGN_NAVIGATION_PLANNER_SETTINGS_INIT;
    plannerSettings.descriptor = &plannerDescriptor;
    plannerSettings.user_data = &host;
    plannerSettings.retain = retain;
    plannerSettings.release = release;
    RgnNavigationPlanner* planner{};
    check(rgn_navigation_planner_create(&plannerSettings, &planner) == RGN_NAVIGATION_SUCCESS,
          "planner");
    check(rgn_navigation_path_find(volume, &query, &host.source) == RGN_NAVIGATION_SUCCESS,
          "old source");
    check(rgn_navigation_volume_set_occupied(volume, 3, 3, 3, 1) == RGN_NAVIGATION_SUCCESS,
          "mutate generation");
    RgnNavigationPath* stale{};
    check(rgn_navigation_planner_find_path(planner, volume, &query, &stale)
                  != RGN_NAVIGATION_SUCCESS
              && !stale,
          "complete path relabeled a stale generation");
    rgn_navigation_planner_destroy(planner);
    rgn_navigation_provider_destroy(provider);
    rgn_navigation_volume_destroy(volume);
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
