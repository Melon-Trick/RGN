#include <beyond_the_stars/engine/configuration/resolution_setup.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

#include <array>
#include <cstddef>
#include <cstring>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
BtsPluginVolumeView view(BtsNavigationProvider* provider) {
    BtsPluginVolumeView result{};
    result.struct_size = sizeof(result);
    result.struct_version = BTS_PLUGIN_STRUCT_VERSION_1;
    check(bts_navigation_provider_volume_view(provider, &result) == BTS_NAVIGATION_SUCCESS,
          "volume view");
    return result;
}
void legacyVolume() {
    BtsNavigationVolumeCreateInfo config = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {4, 4, 4}};
    config.voxel_size = 1;
    // This old client's tail padding is deliberately nonzero; it is not a new settings field.
    config.struct_size = 64;
    config.reserved = 0xFFFFFFFFU;
    config.obstacle_padding = std::numeric_limits<float>::quiet_NaN();
    alignas(BtsNavigationVolumeCreateInfo) std::array<std::byte, 64> old{};
    std::memcpy(old.data(), &config, old.size());
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(
              reinterpret_cast<const BtsNavigationVolumeCreateInfo*>(old.data()), &volume)
              == BTS_NAVIGATION_SUCCESS,
          "legacy prefix and dirty tail padding");
    bts_navigation_volume_destroy(volume);
    config.struct_size = sizeof(config);
    check(bts_navigation_volume_create(&config, &volume) == BTS_NAVIGATION_INVALID_ARGUMENT
              && !volume,
          "invalid extension");
    config.reserved = 0;
    config.obstacle_padding = 0;
    config.maximum_distance_field_voxels = 0;
    config.maximum_propagated_distance = 0;
    check(bts_navigation_volume_create(&config, &volume) == BTS_NAVIGATION_SUCCESS,
          "disabled distance propagation");
    bts_navigation_volume_destroy(volume);
}
void run() {
    legacyVolume();
    const auto configured = beyond_the_stars::resolutionSettings(
        [](auto& s) { s.maximumRegions(7).maximumConnectionGap(0.25F).rejectOverlaps(false); });
    check(configured.maximumRegions == 7 && configured.maximumConnectionGap == 0.25F
              && !configured.rejectOverlaps,
          "builder policy");
    const auto region =
        beyond_the_stars::resolutionRegion("fine", {{0, 0, 0}, {4, 4, 4}}, [](auto& s) {
            s.voxelSize(0.5F)
                .obstaclePadding(0.25F)
                .maximumVoxels(1024)
                .maximumDistanceFieldVoxels(512)
                .maximumPropagatedDistance(2);
        });
    check(region.name == "fine" && region.settings.obstaclePadding == 0.25F
              && region.settings.maximumVoxelCount == 1024
              && region.settings.maximumPropagatedDistanceFieldVoxelCount == 512
              && region.settings.maximumPropagatedDistance == 2,
          "region builder");
    BtsNativeApi api = BTS_NATIVE_API_INIT;
    check(bts_native_get_api(BTS_NATIVE_ABI_VERSION_MAJOR, &api) == BTS_NAVIGATION_SUCCESS,
          "dispatch");
    BtsNavigationResolution* runtime{};
    check(api.resolution_create(&runtime) == BTS_NAVIGATION_SUCCESS, "create");
    BtsResolutionInfo info = BTS_RESOLUTION_INFO_INIT;
    check(api.resolution_info(runtime, &info) == BTS_NAVIGATION_SUCCESS && info.region_count == 0
              && info.generation == 1,
          "empty info");
    std::array<BtsResolutionRegion, 2> regions{
        {BTS_RESOLUTION_REGION_INIT, BTS_RESOLUTION_REGION_INIT}};
    regions[0].volume.bounds = {{0, 0, 0}, {4, 4, 4}};
    regions[0].volume.voxel_size = 0.5F;
    constexpr char name[] = "detail\0retained";
    regions[0].name = name;
    regions[0].name_length = sizeof(name) - 1;
    regions[1].volume.bounds = {{4, 0, 0}, {8, 4, 4}};
    regions[1].volume.voxel_size = 1;
    BtsResolutionSettings settings = BTS_RESOLUTION_SETTINGS_INIT;
    BtsResolutionBuildResult result = BTS_RESOLUTION_BUILD_RESULT_INIT;
    check(api.resolution_build(
              runtime, nullptr, 0, regions.data(), regions.size(), &settings, &result)
                  == BTS_NAVIGATION_SUCCESS
              && result.status == BTS_RESOLUTION_SUCCESS && result.built_regions == 2,
          "publication");
    check(api.resolution_info(runtime, &info) == BTS_NAVIGATION_SUCCESS && info.region_count == 2
              && info.generation == 2,
          "published info");
    BtsResolutionRegion copy = BTS_RESOLUTION_REGION_INIT;
    check(api.resolution_region(runtime, 0, &copy, nullptr, 0) == BTS_NAVIGATION_SUCCESS
              && copy.name_length == sizeof(name) - 1 && !copy.name,
          "name sizing");
    std::array<char, sizeof(name) - 1> buffer{};
    check(api.resolution_region(runtime, 0, &copy, buffer.data(), buffer.size() - 1)
              == BTS_NAVIGATION_INVALID_ARGUMENT,
          "name capacity");
    check(api.resolution_region(runtime, 0, &copy, buffer.data(), buffer.size())
                  == BTS_NAVIGATION_SUCCESS
              && std::memcmp(buffer.data(), name, buffer.size()) == 0
              && copy.volume.voxel_size == 0.5F,
          "name and policy copy");
    BtsNavigationProvider* retained{};
    check(api.resolution_provider(runtime, 0, &retained) == BTS_NAVIGATION_SUCCESS
              && view(retained).voxel_size == 0.5F,
          "retained fine volume");
    BtsVec3 point{7, 1, 1};
    BtsNavigationProvider* coarse{};
    check(api.resolution_provider_at(runtime, &point, &coarse) == BTS_NAVIGATION_SUCCESS
              && view(coarse).voxel_size == 1,
          "coarse lookup");
    bts_navigation_provider_destroy(coarse);
    point = {50, 50, 50};
    check(api.resolution_provider_at(runtime, &point, &coarse) == BTS_NAVIGATION_NOT_READY
              && !coarse,
          "missing lookup");
    auto query = BtsNavigationPathQuery BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {0.75F, 0.75F, 0.75F};
    query.goal = {7.5F, 0.75F, 0.75F};
    for (int direction = 0; direction < 2; ++direction) {
        BtsNavigationPath* path{};
        check(api.resolution_find_path(runtime, &query, &path) == BTS_NAVIGATION_SUCCESS,
              "mixed-resolution route");
        bts_navigation_path_destroy(path);
        std::swap(query.start, query.goal);
    }
    settings.maximum_regions = 1;
    check(api.resolution_build(runtime, nullptr, 100, regions.data(), 2, &settings, &result)
                  == BTS_NAVIGATION_SUCCESS
              && result.status == BTS_RESOLUTION_REGION_BUDGET_EXCEEDED,
          "budget before invalid geometry access");
    settings.maximum_regions = 2;
    regions[1].volume.bounds.min.x = 3;
    check(api.resolution_build(runtime, nullptr, 0, regions.data(), 2, &settings, &result)
                  == BTS_NAVIGATION_SUCCESS
              && result.status == BTS_RESOLUTION_OVERLAPPING_REGIONS,
          "overlap refusal");
    regions[1].volume.bounds.min.x = 4;
    regions[0].volume.maximum_voxels = 1;
    check(api.resolution_build(runtime, nullptr, 0, regions.data(), 2, &settings, &result)
                  == BTS_NAVIGATION_SUCCESS
              && result.status == BTS_RESOLUTION_BUILD_FAILED && result.message[0],
          "build refusal");
    check(api.resolution_info(runtime, &info) == BTS_NAVIGATION_SUCCESS && info.generation == 2,
          "refusals preserve publication");
    regions[0].volume.maximum_voxels = 1024;
    const std::array<BtsTriangle, 2> wall{
        {{{2.2F, 0, 0}, {2.2F, 4, 0}, {2.2F, 4, 4}}, {{2.2F, 0, 0}, {2.2F, 4, 4}, {2.2F, 0, 4}}}};
    check(api.resolution_build(
              runtime, wall.data(), wall.size(), regions.data(), 2, &settings, &result)
                  == BTS_NAVIGATION_SUCCESS
              && result.status == BTS_RESOLUTION_SUCCESS,
          "edited world");
    BtsNavigationProvider* unpadded{};
    check(api.resolution_provider(runtime, 0, &unpadded) == BTS_NAVIGATION_SUCCESS,
          "unpadded provider");
    auto thin = view(unpadded);
    check(!thin.occupied(thin.context, {3, 3, 3}), "unpadded neighbour");
    regions[0].volume.obstacle_padding = 0.6F;
    check(api.resolution_build(
              runtime, wall.data(), wall.size(), regions.data(), 2, &settings, &result)
                  == BTS_NAVIGATION_SUCCESS
              && result.status == BTS_RESOLUTION_SUCCESS,
          "padded build");
    BtsNavigationProvider* padded{};
    check(api.resolution_provider(runtime, 0, &padded) == BTS_NAVIGATION_SUCCESS,
          "padded provider");
    auto thick = view(padded);
    check(thick.occupied(thick.context, {3, 3, 3}), "padding reaches native geometry");
    for (int direction = 0; direction < 2; ++direction) {
        BtsNavigationPath* path{};
        check(api.resolution_find_path(runtime, &query, &path) == BTS_NAVIGATION_NO_PATH && !path,
              "edited wall blocks both directions");
        std::swap(query.start, query.goal);
    }
    check(api.resolution_clear(runtime) == BTS_NAVIGATION_SUCCESS, "clear");
    check(api.resolution_info(runtime, &info) == BTS_NAVIGATION_SUCCESS && !info.region_count
              && info.generation == 5,
          "cleared info");
    api.resolution_destroy(runtime);
    auto frozen = view(retained);
    check(!frozen.occupied(frozen.context, {4, 3, 3}) && !thin.occupied(thin.context, {3, 3, 3})
              && thick.occupied(thick.context, {3, 3, 3}),
          "three independent retained generations");
    bts_navigation_provider_destroy(retained);
    bts_navigation_provider_destroy(unpadded);
    bts_navigation_provider_destroy(padded);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Resolution ABI contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
