#include <rgn/engine/plugins/plugin_path_query.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_find_path(const RgnNavigationVolume* volume,
                                                             RgnVec3 start,
                                                             RgnVec3 goal,
                                                             float agentRadius,
                                                             RgnNavigationPath** outputPath) {
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = start;
    query.goal = goal;
    query.agent_radius = agentRadius;
    return rgn_navigation_path_find(volume, &query, outputPath);
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_find(const RgnNavigationVolume* volume,
                                                             const RgnNavigationPathQuery* query,
                                                             RgnNavigationPath** outputPath) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    const auto options = convertQuery(query);
    if (!volume || !volume->value || !outputPath || !options)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path query");
    return protect([&]() -> RgnNavigationStatus {
        return createPath(
            NavigationPlanner::findPath(
                *volume->value, convert(query->start), convert(query->goal), *options),
            outputPath);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_write_result(
    const RgnNavigationPath* path, const RgnPluginPathRequest* request) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    const auto status = plugin_detail::writePathResult(request, path ? &path->value : nullptr);
    if (status == RGN_PLUGIN_SUCCESS)
        return RGN_NAVIGATION_SUCCESS;
    return fail(status == RGN_PLUGIN_INTERNAL_ERROR ? RGN_NAVIGATION_INTERNAL_ERROR
                                                    : RGN_NAVIGATION_INVALID_ARGUMENT,
                "invalid complete path transfer");
}

void RGN_NATIVE_CALL rgn_navigation_path_destroy(RgnNavigationPath* path) {
    delete path;
}

size_t RGN_NATIVE_CALL rgn_navigation_path_point_count(const RgnNavigationPath* path) {
    return path ? path->value.points.size() : 0;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_get_count(const RgnNavigationPath* path,
                                                                  uint64_t* outputCount) {
    using namespace rgn::ffi_detail;
    if (!path || !outputCount)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path count request");
    *outputCount = static_cast<uint64_t>(path->value.points.size());
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_point(const RgnNavigationPath* path,
                                                              size_t index,
                                                              RgnPathPoint* outputPoint) {
    using namespace rgn::ffi_detail;
    if (!outputPoint)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output point is null");
    RgnNavigationPathPointInfo pointInfo = RGN_NAVIGATION_PATH_POINT_INFO_INIT;
    const RgnNavigationStatus status = rgn_navigation_path_get_point(path, index, &pointInfo);
    if (status == RGN_NAVIGATION_SUCCESS)
        *outputPoint = pointInfo.point;
    return status;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_path_get_point(
    const RgnNavigationPath* path, uint64_t index, RgnNavigationPathPointInfo* outputPoint) {
    using namespace rgn::ffi_detail;
    if (!path || !validStructure(outputPoint, pathPointInfoSize)
        || index > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max()))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path point request");
    const auto nativeIndex = static_cast<std::size_t>(index);
    if (nativeIndex >= path->value.points.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path point request");
    outputPoint->point = convert(path->value.points[nativeIndex]);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_path_get_info(const RgnNavigationPath* path, RgnNavigationPathInfo* outputInfo) {
    using namespace rgn::ffi_detail;
    if (!path || !validStructure(outputInfo, pathInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid path info request");
    outputInfo->point_count = static_cast<uint64_t>(path->value.points.size());
    outputInfo->cost = path->value.cost;
    outputInfo->length = path->value.length;
    outputInfo->minimum_clearance = path->value.minimumClearance;
    outputInfo->expanded_nodes = path->value.expandedNodes;
    outputInfo->line_of_sight_checks = path->value.lineOfSightChecks;
    return RGN_NAVIGATION_SUCCESS;
}
} // extern "C"
