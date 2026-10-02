#include <rgn/engine/configuration/resolution_setup.h>
#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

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
RgnPluginVolumeView view(RgnNavigationProvider* provider) {
    RgnPluginVolumeView result{};
    result.struct_size = sizeof(result);
    result.struct_version = RGN_PLUGIN_STRUCT_VERSION_1;
    check(rgn_navigation_provider_volume_view(provider, &result) == RGN_NAVIGATION_SUCCESS,
          "volume view");
    return result;
}
void legacyVolume() {
    RgnNavigationVolumeCreateInfo config = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {4, 4, 4}};
    config.voxel_size = 1;
    // This old client's tail padding is deliberately nonzero; it is not a new settings field.
    config.struct_size = 64;
    config.reserved = 0xFFFFFFFFU;
    config.obstacle_padding = std::numeric_limits<float>::quiet_NaN();
    alignas(RgnNavigationVolumeCreateInfo) std::array<std::byte, 64> old{};
    std::memcpy(old.data(), &config, old.size());
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(
              reinterpret_cast<const RgnNavigationVolumeCreateInfo*>(old.data()), &volume)
              == RGN_NAVIGATION_SUCCESS,
          "legacy prefix and dirty tail padding");
    rgn_navigation_volume_destroy(volume);
    config.struct_size = sizeof(config);
    check(rgn_navigation_volume_create(&config, &volume) == RGN_NAVIGATION_INVALID_ARGUMENT
              && !volume,
          "invalid extension");
    config.reserved = 0;
    config.obstacle_padding = 0;
    config.maximum_distance_field_voxels = 0;
    config.maximum_propagated_distance = 0;
    check(rgn_navigation_volume_create(&config, &volume) == RGN_NAVIGATION_SUCCESS,
          "disabled distance propagation");
    rgn_navigation_volume_destroy(volume);
}
void run() {
    legacyVolume();
    const auto configured = rgn::resolutionSettings(
        [](auto& s) { s.maximumRegions(7).maximumConnectionGap(0.25F).rejectOverlaps(false); });
    check(configured.maximumRegions == 7 && configured.maximumConnectionGap == 0.25F
              && !configured.rejectOverlaps,
          "builder policy");
    const auto region = rgn::resolutionRegion("fine", {{0, 0, 0}, {4, 4, 4}}, [](auto& s) {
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
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    check(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS,
          "dispatch");
    RgnNavigationResolution* runtime{};
    check(api.resolution_create(&runtime) == RGN_NAVIGATION_SUCCESS, "create");
    RgnResolutionInfo info = RGN_RESOLUTION_INFO_INIT;
    check(api.resolution_info(runtime, &info) == RGN_NAVIGATION_SUCCESS && info.region_count == 0
              && info.generation == 1,
          "empty info");
    std::array<RgnResolutionRegion, 2> regions{
        {RGN_RESOLUTION_REGION_INIT, RGN_RESOLUTION_REGION_INIT}};
    regions[0].volume.bounds = {{0, 0, 0}, {4, 4, 4}};
    regions[0].volume.voxel_size = 0.5F;
    constexpr char name[] = "detail\0retained";
    regions[0].name = name;
    regions[0].name_length = sizeof(name) - 1;
    regions[1].volume.bounds = {{4, 0, 0}, {8, 4, 4}};
    regions[1].volume.voxel_size = 1;
    RgnResolutionSettings settings = RGN_RESOLUTION_SETTINGS_INIT;
    RgnResolutionBuildResult result = RGN_RESOLUTION_BUILD_RESULT_INIT;
    check(api.resolution_build(
              runtime, nullptr, 0, regions.data(), regions.size(), &settings, &result)
                  == RGN_NAVIGATION_SUCCESS
              && result.status == RGN_RESOLUTION_SUCCESS && result.built_regions == 2,
          "publication");
    check(api.resolution_info(runtime, &info) == RGN_NAVIGATION_SUCCESS && info.region_count == 2
              && info.generation == 2,
          "published info");
    RgnResolutionRegion copy = RGN_RESOLUTION_REGION_INIT;
    check(api.resolution_region(runtime, 0, &copy, nullptr, 0) == RGN_NAVIGATION_SUCCESS
              && copy.name_length == sizeof(name) - 1 && !copy.name,
          "name sizing");
    std::array<char, sizeof(name) - 1> buffer{};
    check(api.resolution_region(runtime, 0, &copy, buffer.data(), buffer.size() - 1)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "name capacity");
    check(api.resolution_region(runtime, 0, &copy, buffer.data(), buffer.size())
                  == RGN_NAVIGATION_SUCCESS
              && std::memcmp(buffer.data(), name, buffer.size()) == 0
              && copy.volume.voxel_size == 0.5F,
          "name and policy copy");
    RgnNavigationProvider* retained{};
    check(api.resolution_provider(runtime, 0, &retained) == RGN_NAVIGATION_SUCCESS
              && view(retained).voxel_size == 0.5F,
          "retained fine volume");
    RgnVec3 point{7, 1, 1};
    RgnNavigationProvider* coarse{};
    check(api.resolution_provider_at(runtime, &point, &coarse) == RGN_NAVIGATION_SUCCESS
              && view(coarse).voxel_size == 1,
          "coarse lookup");
    rgn_navigation_provider_destroy(coarse);
    point = {50, 50, 50};
    check(api.resolution_provider_at(runtime, &point, &coarse) == RGN_NAVIGATION_NOT_READY
              && !coarse,
          "missing lookup");
    auto query = RgnNavigationPathQuery RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = {0.75F, 0.75F, 0.75F};
    query.goal = {7.5F, 0.75F, 0.75F};
    for (int direction = 0; direction < 2; ++direction) {
        RgnNavigationPath* path{};
        check(api.resolution_find_path(runtime, &query, &path) == RGN_NAVIGATION_SUCCESS,
              "mixed-resolution route");
        rgn_navigation_path_destroy(path);
        std::swap(query.start, query.goal);
    }
    settings.maximum_regions = 1;
    check(api.resolution_build(runtime, nullptr, 100, regions.data(), 2, &settings, &result)
                  == RGN_NAVIGATION_SUCCESS
              && result.status == RGN_RESOLUTION_REGION_BUDGET_EXCEEDED,
          "budget before invalid geometry access");
    settings.maximum_regions = 2;
    regions[1].volume.bounds.min.x = 3;
    check(api.resolution_build(runtime, nullptr, 0, regions.data(), 2, &settings, &result)
                  == RGN_NAVIGATION_SUCCESS
              && result.status == RGN_RESOLUTION_OVERLAPPING_REGIONS,
          "overlap refusal");
    regions[1].volume.bounds.min.x = 4;
    regions[0].volume.maximum_voxels = 1;
    check(api.resolution_build(runtime, nullptr, 0, regions.data(), 2, &settings, &result)
                  == RGN_NAVIGATION_SUCCESS
              && result.status == RGN_RESOLUTION_BUILD_FAILED && result.message[0],
          "build refusal");
    check(api.resolution_info(runtime, &info) == RGN_NAVIGATION_SUCCESS && info.generation == 2,
          "refusals preserve publication");
    regions[0].volume.maximum_voxels = 1024;
    const std::array<RgnTriangle, 2> wall{
        {{{2.2F, 0, 0}, {2.2F, 4, 0}, {2.2F, 4, 4}}, {{2.2F, 0, 0}, {2.2F, 4, 4}, {2.2F, 0, 4}}}};
    check(api.resolution_build(
              runtime, wall.data(), wall.size(), regions.data(), 2, &settings, &result)
                  == RGN_NAVIGATION_SUCCESS
              && result.status == RGN_RESOLUTION_SUCCESS,
          "edited world");
    RgnNavigationProvider* unpadded{};
    check(api.resolution_provider(runtime, 0, &unpadded) == RGN_NAVIGATION_SUCCESS,
          "unpadded provider");
    auto thin = view(unpadded);
    check(!thin.occupied(thin.context, {3, 3, 3}), "unpadded neighbour");
    regions[0].volume.obstacle_padding = 0.6F;
    check(api.resolution_build(
              runtime, wall.data(), wall.size(), regions.data(), 2, &settings, &result)
                  == RGN_NAVIGATION_SUCCESS
              && result.status == RGN_RESOLUTION_SUCCESS,
          "padded build");
    RgnNavigationProvider* padded{};
    check(api.resolution_provider(runtime, 0, &padded) == RGN_NAVIGATION_SUCCESS,
          "padded provider");
    auto thick = view(padded);
    check(thick.occupied(thick.context, {3, 3, 3}), "padding reaches native geometry");
    for (int direction = 0; direction < 2; ++direction) {
        RgnNavigationPath* path{};
        check(api.resolution_find_path(runtime, &query, &path) == RGN_NAVIGATION_NO_PATH && !path,
              "edited wall blocks both directions");
        std::swap(query.start, query.goal);
    }
    check(api.resolution_clear(runtime) == RGN_NAVIGATION_SUCCESS, "clear");
    check(api.resolution_info(runtime, &info) == RGN_NAVIGATION_SUCCESS && !info.region_count
              && info.generation == 5,
          "cleared info");
    api.resolution_destroy(runtime);
    auto frozen = view(retained);
    check(!frozen.occupied(frozen.context, {4, 3, 3}) && !thin.occupied(thin.context, {3, 3, 3})
              && thick.occupied(thick.context, {3, 3, 3}),
          "three independent retained generations");
    rgn_navigation_provider_destroy(retained);
    rgn_navigation_provider_destroy(unpadded);
    rgn_navigation_provider_destroy(padded);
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
