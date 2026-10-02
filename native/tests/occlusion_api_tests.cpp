#include <rgn/native_api.h>
#include <rgn/plugin_api.h>

#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
RgnPluginVolumeView view(RgnNavigationProvider* provider) {
    RgnPluginVolumeView out{};
    out.struct_size = sizeof(out);
    out.struct_version = 1;
    check(rgn_navigation_provider_volume_view(provider, &out) == 0, "view");
    return out;
}
bool occupied(RgnNavigationVolume* volume, RgnPluginInt3 cell) {
    RgnNavigationProvider* provider{};
    check(rgn_navigation_volume_capture_provider(volume, &provider) == 0, "capture");
    auto data = view(provider);
    const bool result = data.occupied(data.context, cell) != 0;
    rgn_navigation_provider_destroy(provider);
    return result;
}
void paths(RgnNavigationVolume* volume, bool open) {
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = {0.5F, 1.5F, 1.5F};
    query.goal = {3.5F, 1.5F, 1.5F};
    for (int direction = 0; direction < 2; ++direction) {
        RgnNavigationPath* path{};
        const auto status = rgn_navigation_path_find(volume, &query, &path);
        check(status == (open ? RGN_NAVIGATION_SUCCESS : RGN_NAVIGATION_NO_PATH),
              "forward/reverse occupancy route");
        rgn_navigation_path_destroy(path);
        const auto start = query.start;
        query.start = query.goal;
        query.goal = start;
    }
}
void run() {
    RgnNavigationVolumeCreateInfo config = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {4, 4, 4}};
    config.voxel_size = 1;
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(&config, &volume) == 0, "create volume");
    RgnRetainedBudget* denied{};
    check(rgn_navigation_retained_budget_create(0, &denied) == 0, "zero budget");
    RgnNavigationOcclusion* first{};
    check(rgn_navigation_occlusion_create(volume, denied, &first) == RGN_NAVIGATION_OUT_OF_MEMORY
              && !first,
          "owner admission");
    rgn_navigation_retained_budget_destroy(denied);
    RgnRetainedBudget* budget{};
    check(rgn_navigation_retained_budget_create(1048576, &budget) == 0, "budget");
    RgnNavigationOcclusion* second{};
    check(rgn_navigation_occlusion_create(volume, budget, &first) == 0, "first owner");
    check(rgn_navigation_occlusion_create(volume, budget, &second) == 0, "second owner");
    RgnRetainedBudgetInfo memory{sizeof(memory), 1, 0, 0};
    check(rgn_navigation_retained_budget_info(budget, &memory) == 0 && memory.used_bytes > 0
              && memory.maximum_bytes == 1048576,
          "ledger info");
    std::vector<RgnInt3> wall;
    for (int y = 0; y < 4; ++y)
        for (int z = 0; z < 4; ++z)
            wall.push_back({2, y, z});
    paths(volume, true);
    check(rgn_navigation_occlusion_update(first, wall.data(), wall.size()) == 0,
          "wall publication");
    paths(volume, false);
    check(rgn_navigation_occlusion_update(second, wall.data(), wall.size()) == 0,
          "overlap publication");
    RgnNavigationProvider* blocked{};
    check(rgn_navigation_volume_capture_provider(volume, &blocked) == 0, "blocked snapshot");
    check(rgn_navigation_occlusion_clear(first) == 0, "clear first");
    paths(volume, false);
    RgnInt3 invalid{-1, 0, 0};
    check(rgn_navigation_occlusion_update(second, &invalid, 1) == RGN_NAVIGATION_NOT_READY,
          "invalid edit refused");
    paths(volume, false);
    rgn_navigation_occlusion_destroy(second);
    paths(volume, true);
    auto old = view(blocked);
    check(old.occupied(old.context, {2, 1, 1}) != 0, "old snapshot remains blocked");
    rgn_navigation_provider_destroy(blocked);
    RgnAvoidanceShape shape = RGN_AVOIDANCE_SHAPE_INIT;
    shape.radius = 0.49F;
    RgnMotionTransform transform{{1.5F, 1.5F, 1.5F}, {1, 0, 0}, {0, 0, 1}};
    check(rgn_navigation_occlusion_update_shape(first, &shape, &transform, 64) == 0, "sphere");
    RgnOcclusionInfo info{sizeof(info), 1, 0, 0};
    check(rgn_navigation_occlusion_info(first, &info) == 0 && info.volume_id != 0
              && info.voxel_count == 1,
          "sphere cells");
    check(occupied(volume, {1, 1, 1}), "sphere occupied");
    shape.type = RGN_AVOIDANCE_CAPSULE;
    shape.half_height = 1;
    check(rgn_navigation_occlusion_update_shape(first, &shape, &transform, 64) == 0, "capsule");
    check(rgn_navigation_occlusion_info(first, &info) == 0 && info.voxel_count == 3,
          "capsule cells");
    shape.type = RGN_AVOIDANCE_ORIENTED_BOX;
    shape.half_extents = {0.49F, 1.49F, 0.49F};
    transform.forward = {0, 1, 0};
    check(rgn_navigation_occlusion_update_shape(first, &shape, &transform, 1)
              == RGN_NAVIGATION_NOT_READY,
          "raster budget refusal");
    check(rgn_navigation_occlusion_info(first, &info) == 0 && info.voxel_count == 3,
          "refusal keeps previous cells");
    check(rgn_navigation_occlusion_update_shape(first, &shape, &transform, 64) == 0, "rotated box");
    uint64_t count{};
    check(rgn_navigation_occlusion_copy_voxels(first, nullptr, 0, &count) == 0 && count == 3,
          "cell count");
    std::array<RgnInt3, 3> cells{};
    check(rgn_navigation_occlusion_copy_voxels(first, cells.data(), cells.size(), &count) == 0,
          "copy cells");
    check(occupied(volume, {0, 1, 1}) && occupied(volume, {2, 1, 1})
              && !occupied(volume, {1, 1, 2}),
          "transformed box axes");
    check(rgn_navigation_occlusion_copy_voxels(first, cells.data(), 1, &count)
              == RGN_NAVIGATION_INVALID_ARGUMENT,
          "short output");
    rgn_navigation_retained_budget_destroy(budget);
    rgn_navigation_volume_destroy(volume);
    check(rgn_navigation_occlusion_update(first, cells.data(), cells.size()) == 0,
          "owner survives volume/budget destruction");
    check(rgn_navigation_occlusion_clear(first) == 0, "retained clear");
    rgn_navigation_occlusion_destroy(first);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Autonomous occlusion C contracts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
