
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void run() {
    using namespace beyond_the_stars;
    BtsNavigationVolumeCreateInfo info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&info, &volume) == BTS_NAVIGATION_SUCCESS, "volume");
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    query.maximum_corridor_cells = 128;
    BtsNavigationPath* source{};
    check(bts_navigation_path_find(volume, &query, &source) == BTS_NAVIGATION_SUCCESS, "source");
    bts_navigation_volume_destroy(volume);
    auto& path = source->value;
    check(!path.topology.empty(), "real topology required");
    path.topology.push_back(path.topology.front());
    path.points.front().curvature = 0.125F;
    path.points.front().referenceFrame = 7;
    path.points.front().clearance = std::numeric_limits<float>::infinity();
    path.referenceFrameRevisions.push_back({7, 9, {}});
    path.portalTraversals.push_back({{1, 2, {1, 1, 1}, {2, 2, 2}, 3, 99}, 1});
    path.discontinuities.push_back({23, 42, 0, 1});
    path.postProcess = {11, 12, 13, 14, 15, 16, 17, true};
    path.hierarchyLayer = 2;
    path.hierarchyExpandedNodes = 19;
    path.hierarchyFallback = true;
    auto expected = path;
    BtsNavigationPathData data{};
    data.struct_size = sizeof(data);
    data.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
    BtsNavigationPathDataOwner* owner{};
    check(bts_navigation_path_capture_data(source, &data, &owner) == BTS_NAVIGATION_SUCCESS,
          "capture");
    bts_navigation_path_destroy(source);
    check(data.spans[0].snapshot == data.spans[data.span_count - 1].snapshot, "shared capture");
    BtsNavigationPath* restored{};
    check(bts_navigation_path_create_data(&data, &restored) == BTS_NAVIGATION_SUCCESS, "restore");
    const auto& result = restored->value;
    check(result.points.size() == expected.points.size()
              && result.corridor.size() == expected.corridor.size(),
          "counts");
    check(result.points.front().curvature == 0.125F && result.points.front().referenceFrame == 7
              && std::isinf(result.points.front().clearance),
          "waypoint metadata");
    check(result.referenceFrameRevisions == expected.referenceFrameRevisions
              && result.volumeRevisions == expected.volumeRevisions,
          "provenance");
    check(result.portalTraversals[0].portal.userData == 99
              && result.discontinuities[0].reference == 42,
          "links");
    check(result.postProcess.validationSamples == 17
              && result.postProcess.acceptedSmoothSegments == 16
              && result.postProcess.revertedToRawPath && result.hierarchyLayer == 2
              && result.hierarchyExpandedNodes == 19 && result.hierarchyFallback,
          "work metrics");
    check(result.topology.front().geometry.snapshot == result.topology.back().geometry.snapshot,
          "shared restored geometry");
    for (int fault = 0; fault < 5; ++fault) {
        auto invalid = data;
        if (fault == 0)
            invalid.struct_size = 8;
        if (fault == 1)
            invalid.point_count = UINT64_MAX;
        if (fault == 2)
            invalid.points = nullptr;
        if (fault == 3)
            invalid.summary.cost = std::numeric_limits<float>::quiet_NaN();
        if (fault == 4)
            invalid.summary.hierarchy_fallback = 2;
        BtsNavigationPath* rejected = restored;
        check(bts_navigation_path_create_data(&invalid, &rejected)
                      == BTS_NAVIGATION_INVALID_ARGUMENT
                  && rejected == nullptr,
              "invalid input published");
    }
    BtsPathDataDiscontinuity wrong{23, 42, 0, UINT64_MAX};
    auto invalid = data;
    invalid.discontinuities = &wrong;
    invalid.discontinuity_count = 1;
    BtsNavigationPath* rejected{};
    check(bts_navigation_path_create_data(&invalid, &rejected) == BTS_NAVIGATION_INVALID_ARGUMENT,
          "invalid discontinuity");
    bts_navigation_path_data_destroy(owner);
    check(result.topology.front().geometry.valid(), "captured storage leaked into result");
    bts_navigation_path_destroy(restored);
}
} // namespace
int main() {
    try {
        run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
