#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <exception>
#include <iostream>
#include <stdexcept>
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void run() {
    BtsNavigationVolumeCreateInfo config = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {8, 8, 8}};
    config.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&config, &volume) == BTS_NAVIGATION_SUCCESS, "create");
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    check(bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) == BTS_NAVIGATION_SUCCESS,
          "dispatch");
    BtsNavigationProvider* before{};
    check(api.volume_capture_provider(volume, &before) == BTS_NAVIGATION_SUCCESS, "capture");
    BtsPluginVolumeView old{};
    old.struct_size = sizeof(old);
    old.struct_version = BTS_PLUGIN_STRUCT_VERSION_1;
    check(api.provider_volume_view(before, &old) == BTS_NAVIGATION_SUCCESS, "view");
    check(old.voxel_size == 1 && old.dimensions.x == 8 && old.bounds.max.z == 8, "metadata");
    check(old.contains(old.context, {1, 1, 1}) && !old.contains(old.context, {-1, 1, 1}),
          "contains");
    check(!old.occupied(old.context, {1, 1, 1}) && old.occupied(old.context, {-1, 1, 1}),
          "occupancy");
    check(old.voxel_center(old.context, {1, 1, 1}).x == 1.5F, "center");
    check(old.clearance(old.context, {1, 1, 1}, 2) > 0
              && old.clearance(old.context, {1, 1, 1}, -1) == 0,
          "clearance");
    check(bts_navigation_volume_set_occupied(volume, 1, 1, 1, 1) == BTS_NAVIGATION_SUCCESS, "edit");
    BtsNavigationProvider* after{};
    check(api.volume_capture_provider(volume, &after) == BTS_NAVIGATION_SUCCESS, "edited capture");
    auto edited = old;
    check(api.provider_volume_view(after, &edited) == BTS_NAVIGATION_SUCCESS, "edited view");
    check(!old.occupied(old.context, {1, 1, 1}) && edited.occupied(edited.context, {1, 1, 1})
              && old.revision != edited.revision,
          "stable generation");
    bts_navigation_volume_destroy(volume);
    bts_navigation_provider_destroy(after);
    check(!old.occupied(old.context, {1, 1, 1}), "survives source destruction");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    BtsNavigationPath* path{};
    check(api.provider_find_path(before, &query, &path) == BTS_NAVIGATION_SUCCESS, "forward query");
    bts_navigation_path_destroy(path);
    auto point = query.start;
    query.start = query.goal;
    query.goal = point;
    check(api.provider_find_path(before, &query, &path) == BTS_NAVIGATION_SUCCESS, "reverse query");
    bts_navigation_path_destroy(path);
    old.struct_size = 4;
    check(api.provider_volume_view(before, &old) == BTS_NAVIGATION_INVALID_ARGUMENT, "short view");
    check(api.volume_capture_provider(nullptr, &after) == BTS_NAVIGATION_INVALID_ARGUMENT && !after,
          "null source clears output");
    bts_navigation_provider_destroy(before);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Immutable provider ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
