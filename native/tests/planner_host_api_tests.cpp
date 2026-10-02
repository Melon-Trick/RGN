#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Host {
    int retained{}, released{}, calls{};
    RgnNavigationVolume* world{};
};
void retain(void* value) {
    ++static_cast<Host*>(value)->retained;
}
void release(void* value) {
    ++static_cast<Host*>(value)->released;
}
RgnPluginPathStatus plan(void* value, const RgnPluginPathRequest* request) {
    auto& host = *static_cast<Host*>(value);
    ++host.calls;
    check(request->volume && request->configuration, "missing query view");
    const auto& view = *request->volume;
    check(view.contains(view.context, {1, 1, 1}) && !view.contains(view.context, {-1, 0, 0}),
          "bounds query");
    check(!view.occupied(view.context, {1, 1, 1}), "snapshot initial cell");
    check(rgn_navigation_volume_set_occupied(host.world, 1, 1, 1, 1) == RGN_NAVIGATION_SUCCESS,
          "edit original");
    check(!view.occupied(view.context, {1, 1, 1}), "callback view changed after edit");
    check(request->configuration->path.connectivity == 18, "query policy lost");
    RgnPathPoint point{};
    point.position = request->start;
    point.clearance = 1;
    point.recommended_speed = 2;
    check(request->writer.append(request->writer.context, &point) == RGN_PLUGIN_SUCCESS,
          "append start");
    point.position = request->goal;
    check(request->writer.append(request->writer.context, &point) == RGN_PLUGIN_SUCCESS,
          "append goal");
    return RGN_PLUGIN_PATH_SUCCESS;
}
void run() {
    RgnNavigationVolumeCreateInfo info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    RgnNavigationVolume* world{};
    check(rgn_navigation_volume_create(&info, &world) == RGN_NAVIGATION_SUCCESS, "create world");
    Host host;
    host.world = world;
    std::string name = "retained host planner";
    RgnPluginPlannerDescriptor descriptor{
        sizeof(RgnPluginPlannerDescriptor), 1, {name.data(), name.size()}, &host, plan, 0};
    RgnNavigationPlannerSettings settings = RGN_NAVIGATION_PLANNER_SETTINGS_INIT;
    settings.descriptor = &descriptor;
    settings.user_data = &host;
    settings.retain = retain;
    settings.release = release;
    RgnNavigationPlanner* planner{};
    check(rgn_navigation_planner_create(&settings, &planner) == RGN_NAVIGATION_SUCCESS,
          "create planner");
    name.assign(name.size(), 'x');
    descriptor.plan = nullptr;
    RgnNavigationPlannerRegistry* registry{};
    check(rgn_navigation_planner_registry_create(&registry) == RGN_NAVIGATION_SUCCESS, "registry");
    uint64_t token{};
    check(rgn_navigation_planner_registry_register(registry, planner, &token)
                  == RGN_NAVIGATION_SUCCESS
              && token,
          "register");
    char text[32]{};
    std::size_t count{};
    check(rgn_navigation_planner_copy_name(planner, text, sizeof(text), &count)
                  == RGN_NAVIGATION_SUCCESS
              && std::string(text, count) == "retained host planner",
          "descriptor name was borrowed");
    rgn_navigation_planner_destroy(planner);
    check(host.released == 0, "registry retains owner");
    check(rgn_navigation_planner_registry_resolve(registry, token, &planner)
              == RGN_NAVIGATION_SUCCESS,
          "resolve");
    check(rgn_navigation_planner_registry_unregister(registry, token) == RGN_NAVIGATION_SUCCESS,
          "unregister");
    RgnNavigationPlanner* missing{};
    check(rgn_navigation_planner_registry_resolve(registry, token, &missing)
                  == RGN_NAVIGATION_NOT_READY
              && !missing,
          "stale token");
    uint64_t replacement{};
    check(rgn_navigation_planner_registry_register(registry, planner, &replacement)
                  == RGN_NAVIGATION_SUCCESS
              && replacement != token,
          "generation reused");
    check(rgn_navigation_planner_registry_clear(registry) == RGN_NAVIGATION_SUCCESS, "clear");
    rgn_navigation_planner_registry_destroy(registry);
    check(host.released == 0, "resolved planner retains owner");
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    query.agent_radius = 0;
    query.connectivity = 18;
    RgnNavigationPath* path{};
    check(rgn_navigation_planner_find_path(planner, world, &query, &path) == RGN_NAVIGATION_SUCCESS
              && path,
          "host query");
    rgn_navigation_path_destroy(path);
    rgn_navigation_planner_destroy(planner);
    check(host.calls == 1 && host.retained == 1 && host.released == 1, "owner balance");
    check(rgn_navigation_volume_set_occupied(world, 1, 1, 1, 0) == RGN_NAVIGATION_SUCCESS,
          "reset world");
    for (RgnNavigationSearchAlgorithm algorithm = 1; algorithm <= 5; ++algorithm) {
        check(rgn_navigation_planner_builtin(algorithm, &planner) == RGN_NAVIGATION_SUCCESS,
              "builtin");
        RgnNavigationSearchAlgorithm actual{};
        check(rgn_navigation_planner_get_algorithm(planner, &actual) == RGN_NAVIGATION_SUCCESS
                  && actual == algorithm,
              "algorithm identity");
        check(rgn_navigation_planner_find_path(planner, world, &query, &path)
                  == RGN_NAVIGATION_SUCCESS,
              "builtin path");
        rgn_navigation_path_destroy(path);
        std::swap(query.start, query.goal);
        check(rgn_navigation_planner_find_path(planner, world, &query, &path)
                  == RGN_NAVIGATION_SUCCESS,
              "reverse builtin path");
        rgn_navigation_path_destroy(path);
        rgn_navigation_planner_destroy(planner);
    }
    check(rgn_navigation_planner_builtin(0, &planner) == RGN_NAVIGATION_INVALID_ARGUMENT
              && !planner,
          "invalid algorithm");
    rgn_navigation_volume_destroy(world);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "planner host contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
