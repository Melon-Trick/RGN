#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/plugin_api.h>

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
BtsPluginVolumeView view(BtsNavigationProvider* provider) {
    BtsPluginVolumeView out{};
    out.struct_size = sizeof(out);
    out.struct_version = 1;
    check(bts_navigation_provider_volume_view(provider, &out) == 0, "view");
    return out;
}
bool occupied(BtsNavigationVolume* volume, BtsPluginInt3 cell) {
    BtsNavigationProvider* provider{};
    check(bts_navigation_volume_capture_provider(volume, &provider) == 0, "capture");
    auto data = view(provider);
    const bool result = data.occupied(data.context, cell) != 0;
    bts_navigation_provider_destroy(provider);
    return result;
}
void paths(BtsNavigationVolume* volume, bool open) {
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {0.5F, 1.5F, 1.5F};
    query.goal = {3.5F, 1.5F, 1.5F};
    for (int direction = 0; direction < 2; ++direction) {
        BtsNavigationPath* path{};
        const auto status = bts_navigation_path_find(volume, &query, &path);
        check(status == (open ? BTS_NAVIGATION_SUCCESS : BTS_NAVIGATION_NO_PATH),
              "forward/reverse occupancy route");
        bts_navigation_path_destroy(path);
        const auto start = query.start;
        query.start = query.goal;
        query.goal = start;
    }
}
void run() {
    BtsNavigationVolumeCreateInfo config = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    config.bounds = {{0, 0, 0}, {4, 4, 4}};
    config.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&config, &volume) == 0, "create volume");
    BtsRetainedBudget* denied{};
    check(bts_navigation_retained_budget_create(0, &denied) == 0, "zero budget");
    BtsNavigationOcclusion* first{};
    check(bts_navigation_occlusion_create(volume, denied, &first) == BTS_NAVIGATION_OUT_OF_MEMORY
              && !first,
          "owner admission");
    bts_navigation_retained_budget_destroy(denied);
    BtsRetainedBudget* budget{};
    check(bts_navigation_retained_budget_create(1048576, &budget) == 0, "budget");
    BtsNavigationOcclusion* second{};
    check(bts_navigation_occlusion_create(volume, budget, &first) == 0, "first owner");
    check(bts_navigation_occlusion_create(volume, budget, &second) == 0, "second owner");
    BtsRetainedBudgetInfo memory{sizeof(memory), 1, 0, 0};
    check(bts_navigation_retained_budget_info(budget, &memory) == 0 && memory.used_bytes > 0
              && memory.maximum_bytes == 1048576,
          "ledger info");
    std::vector<BtsInt3> wall;
    for (int y = 0; y < 4; ++y)
        for (int z = 0; z < 4; ++z)
            wall.push_back({2, y, z});
    paths(volume, true);
    check(bts_navigation_occlusion_update(first, wall.data(), wall.size()) == 0,
          "wall publication");
    paths(volume, false);
    check(bts_navigation_occlusion_update(second, wall.data(), wall.size()) == 0,
          "overlap publication");
    BtsNavigationProvider* blocked{};
    check(bts_navigation_volume_capture_provider(volume, &blocked) == 0, "blocked snapshot");
    check(bts_navigation_occlusion_clear(first) == 0, "clear first");
    paths(volume, false);
    BtsInt3 invalid{-1, 0, 0};
    check(bts_navigation_occlusion_update(second, &invalid, 1) == BTS_NAVIGATION_NOT_READY,
          "invalid edit refused");
    paths(volume, false);
    bts_navigation_occlusion_destroy(second);
    paths(volume, true);
    auto old = view(blocked);
    check(old.occupied(old.context, {2, 1, 1}) != 0, "old snapshot remains blocked");
    bts_navigation_provider_destroy(blocked);
    BtsAvoidanceShape shape = BTS_AVOIDANCE_SHAPE_INIT;
    shape.radius = 0.49F;
    BtsMotionTransform transform{{1.5F, 1.5F, 1.5F}, {1, 0, 0}, {0, 0, 1}};
    check(bts_navigation_occlusion_update_shape(first, &shape, &transform, 64) == 0, "sphere");
    BtsOcclusionInfo info{sizeof(info), 1, 0, 0};
    check(bts_navigation_occlusion_info(first, &info) == 0 && info.volume_id != 0
              && info.voxel_count == 1,
          "sphere cells");
    check(occupied(volume, {1, 1, 1}), "sphere occupied");
    shape.type = BTS_AVOIDANCE_CAPSULE;
    shape.half_height = 1;
    check(bts_navigation_occlusion_update_shape(first, &shape, &transform, 64) == 0, "capsule");
    check(bts_navigation_occlusion_info(first, &info) == 0 && info.voxel_count == 3,
          "capsule cells");
    shape.type = BTS_AVOIDANCE_ORIENTED_BOX;
    shape.half_extents = {0.49F, 1.49F, 0.49F};
    transform.forward = {0, 1, 0};
    check(bts_navigation_occlusion_update_shape(first, &shape, &transform, 1)
              == BTS_NAVIGATION_NOT_READY,
          "raster budget refusal");
    check(bts_navigation_occlusion_info(first, &info) == 0 && info.voxel_count == 3,
          "refusal keeps previous cells");
    check(bts_navigation_occlusion_update_shape(first, &shape, &transform, 64) == 0, "rotated box");
    uint64_t count{};
    check(bts_navigation_occlusion_copy_voxels(first, nullptr, 0, &count) == 0 && count == 3,
          "cell count");
    std::array<BtsInt3, 3> cells{};
    check(bts_navigation_occlusion_copy_voxels(first, cells.data(), cells.size(), &count) == 0,
          "copy cells");
    check(occupied(volume, {0, 1, 1}) && occupied(volume, {2, 1, 1})
              && !occupied(volume, {1, 1, 2}),
          "transformed box axes");
    check(bts_navigation_occlusion_copy_voxels(first, cells.data(), 1, &count)
              == BTS_NAVIGATION_INVALID_ARGUMENT,
          "short output");
    bts_navigation_retained_budget_destroy(budget);
    bts_navigation_volume_destroy(volume);
    check(bts_navigation_occlusion_update(first, cells.data(), cells.size()) == 0,
          "owner survives volume/budget destruction");
    check(bts_navigation_occlusion_clear(first) == 0, "retained clear");
    bts_navigation_occlusion_destroy(first);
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
