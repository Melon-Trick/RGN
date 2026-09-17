#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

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
    BtsNavigationVolume* world{};
};
void retain(void* value) {
    ++static_cast<Host*>(value)->retained;
}
void release(void* value) {
    ++static_cast<Host*>(value)->released;
}
BtsPluginPathStatus plan(void* value, const BtsPluginPathRequest* request) {
    auto& host = *static_cast<Host*>(value);
    ++host.calls;
    check(request->volume && request->configuration, "missing query view");
    const auto& view = *request->volume;
    check(view.contains(view.context, {1, 1, 1}) && !view.contains(view.context, {-1, 0, 0}),
          "bounds query");
    check(!view.occupied(view.context, {1, 1, 1}), "snapshot initial cell");
    check(bts_navigation_volume_set_occupied(host.world, 1, 1, 1, 1) == BTS_NAVIGATION_SUCCESS,
          "edit original");
    check(!view.occupied(view.context, {1, 1, 1}), "callback view changed after edit");
    check(request->configuration->path.connectivity == 18, "query policy lost");
    BtsPathPoint point{};
    point.position = request->start;
    point.clearance = 1;
    point.recommended_speed = 2;
    check(request->writer.append(request->writer.context, &point) == BTS_PLUGIN_SUCCESS,
          "append start");
    point.position = request->goal;
    check(request->writer.append(request->writer.context, &point) == BTS_PLUGIN_SUCCESS,
          "append goal");
    return BTS_PLUGIN_PATH_SUCCESS;
}
void run() {
    BtsNavigationVolumeCreateInfo info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    BtsNavigationVolume* world{};
    check(bts_navigation_volume_create(&info, &world) == BTS_NAVIGATION_SUCCESS, "create world");
    Host host;
    host.world = world;
    std::string name = "retained host planner";
    BtsPluginPlannerDescriptor descriptor{
        sizeof(BtsPluginPlannerDescriptor), 1, {name.data(), name.size()}, &host, plan, 0};
    BtsNavigationPlannerSettings settings = BTS_NAVIGATION_PLANNER_SETTINGS_INIT;
    settings.descriptor = &descriptor;
    settings.user_data = &host;
    settings.retain = retain;
    settings.release = release;
    BtsNavigationPlanner* planner{};
    check(bts_navigation_planner_create(&settings, &planner) == BTS_NAVIGATION_SUCCESS,
          "create planner");
    name.assign(name.size(), 'x');
    descriptor.plan = nullptr;
    BtsNavigationPlannerRegistry* registry{};
    check(bts_navigation_planner_registry_create(&registry) == BTS_NAVIGATION_SUCCESS, "registry");
    uint64_t token{};
    check(bts_navigation_planner_registry_register(registry, planner, &token)
                  == BTS_NAVIGATION_SUCCESS
              && token,
          "register");
    char text[32]{};
    std::size_t count{};
    check(bts_navigation_planner_copy_name(planner, text, sizeof(text), &count)
                  == BTS_NAVIGATION_SUCCESS
              && std::string(text, count) == "retained host planner",
          "descriptor name was borrowed");
    bts_navigation_planner_destroy(planner);
    check(host.released == 0, "registry retains owner");
    check(bts_navigation_planner_registry_resolve(registry, token, &planner)
              == BTS_NAVIGATION_SUCCESS,
          "resolve");
    check(bts_navigation_planner_registry_unregister(registry, token) == BTS_NAVIGATION_SUCCESS,
          "unregister");
    BtsNavigationPlanner* missing{};
    check(bts_navigation_planner_registry_resolve(registry, token, &missing)
                  == BTS_NAVIGATION_NOT_READY
              && !missing,
          "stale token");
    uint64_t replacement{};
    check(bts_navigation_planner_registry_register(registry, planner, &replacement)
                  == BTS_NAVIGATION_SUCCESS
              && replacement != token,
          "generation reused");
    check(bts_navigation_planner_registry_clear(registry) == BTS_NAVIGATION_SUCCESS, "clear");
    bts_navigation_planner_registry_destroy(registry);
    check(host.released == 0, "resolved planner retains owner");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    query.agent_radius = 0;
    query.connectivity = 18;
    BtsNavigationPath* path{};
    check(bts_navigation_planner_find_path(planner, world, &query, &path) == BTS_NAVIGATION_SUCCESS
              && path,
          "host query");
    bts_navigation_path_destroy(path);
    bts_navigation_planner_destroy(planner);
    check(host.calls == 1 && host.retained == 1 && host.released == 1, "owner balance");
    check(bts_navigation_volume_set_occupied(world, 1, 1, 1, 0) == BTS_NAVIGATION_SUCCESS,
          "reset world");
    for (BtsNavigationSearchAlgorithm algorithm = 1; algorithm <= 5; ++algorithm) {
        check(bts_navigation_planner_builtin(algorithm, &planner) == BTS_NAVIGATION_SUCCESS,
              "builtin");
        BtsNavigationSearchAlgorithm actual{};
        check(bts_navigation_planner_get_algorithm(planner, &actual) == BTS_NAVIGATION_SUCCESS
                  && actual == algorithm,
              "algorithm identity");
        check(bts_navigation_planner_find_path(planner, world, &query, &path)
                  == BTS_NAVIGATION_SUCCESS,
              "builtin path");
        bts_navigation_path_destroy(path);
        std::swap(query.start, query.goal);
        check(bts_navigation_planner_find_path(planner, world, &query, &path)
                  == BTS_NAVIGATION_SUCCESS,
              "reverse builtin path");
        bts_navigation_path_destroy(path);
        bts_navigation_planner_destroy(planner);
    }
    check(bts_navigation_planner_builtin(0, &planner) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !planner,
          "invalid algorithm");
    bts_navigation_volume_destroy(world);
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
