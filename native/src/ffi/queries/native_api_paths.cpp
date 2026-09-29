#include <beyond_the_stars/engine/plugins/plugin_path_query.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_find_path(const BtsNavigationVolume* volume,
                                                             BtsVec3 start,
                                                             BtsVec3 goal,
                                                             float agentRadius,
                                                             BtsNavigationPath** outputPath) {
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = start;
    query.goal = goal;
    query.agent_radius = agentRadius;
    return bts_navigation_path_find(volume, &query, outputPath);
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_find(const BtsNavigationVolume* volume,
                                                             const BtsNavigationPathQuery* query,
                                                             BtsNavigationPath** outputPath) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    const auto options = convertQuery(query);
    if (!volume || !volume->value || !outputPath || !options)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path query");
    return protect([&]() -> BtsNavigationStatus {
        return createPath(
            NavigationPlanner::findPath(
                *volume->value, convert(query->start), convert(query->goal), *options),
            outputPath);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_write_result(
    const BtsNavigationPath* path, const BtsPluginPathRequest* request) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    const auto status = plugin_detail::writePathResult(request, path ? &path->value : nullptr);
    if (status == BTS_PLUGIN_SUCCESS)
        return BTS_NAVIGATION_SUCCESS;
    return fail(status == BTS_PLUGIN_INTERNAL_ERROR ? BTS_NAVIGATION_INTERNAL_ERROR
                                                    : BTS_NAVIGATION_INVALID_ARGUMENT,
                "invalid complete path transfer");
}

void BTS_NATIVE_CALL bts_navigation_path_destroy(BtsNavigationPath* path) {
    delete path;
}

size_t BTS_NATIVE_CALL bts_navigation_path_point_count(const BtsNavigationPath* path) {
    return path ? path->value.points.size() : 0;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_get_count(const BtsNavigationPath* path,
                                                                  uint64_t* outputCount) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !outputCount)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path count request");
    *outputCount = static_cast<uint64_t>(path->value.points.size());
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_point(const BtsNavigationPath* path,
                                                              size_t index,
                                                              BtsPathPoint* outputPoint) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputPoint)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output point is null");
    BtsNavigationPathPointInfo pointInfo = BTS_NAVIGATION_PATH_POINT_INFO_INIT;
    const BtsNavigationStatus status = bts_navigation_path_get_point(path, index, &pointInfo);
    if (status == BTS_NAVIGATION_SUCCESS)
        *outputPoint = pointInfo.point;
    return status;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_path_get_point(
    const BtsNavigationPath* path, uint64_t index, BtsNavigationPathPointInfo* outputPoint) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !validStructure(outputPoint, pathPointInfoSize)
        || index > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max()))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path point request");
    const auto nativeIndex = static_cast<std::size_t>(index);
    if (nativeIndex >= path->value.points.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path point request");
    outputPoint->point = convert(path->value.points[nativeIndex]);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_path_get_info(const BtsNavigationPath* path, BtsNavigationPathInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
    if (!path || !validStructure(outputInfo, pathInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid path info request");
    outputInfo->point_count = static_cast<uint64_t>(path->value.points.size());
    outputInfo->cost = path->value.cost;
    outputInfo->length = path->value.length;
    outputInfo->minimum_clearance = path->value.minimumClearance;
    outputInfo->expanded_nodes = path->value.expandedNodes;
    outputInfo->line_of_sight_checks = path->value.lineOfSightChecks;
    return BTS_NAVIGATION_SUCCESS;
}
} // extern "C"
