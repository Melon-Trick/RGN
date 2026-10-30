#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/planning/dynamic/navigation_dynamic_replanner.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnNavigationReplan {
    NavigationReplanResult value;
};
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_volume_repair(const RgnNavigationVolume* volume,
                             const RgnNavigationPath* path,
                             const RgnNavigationPathQuery* query,
                             const RgnReplanSettings* settings,
                             RgnNavigationReplan** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null repair output");
    *output = nullptr;
    if (!volume || !volume->value || !path || !validStructure(settings, sizeof(*settings))
        || settings->reserved || settings->enable_partial_replan > 1
        || settings->maximum_validated_segments > std::numeric_limits<std::size_t>::max()
        || settings->maximum_repair_candidates > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid repair input");
    const NavigationReplanSettings limits{
        static_cast<std::size_t>(settings->maximum_validated_segments),
        static_cast<std::size_t>(settings->maximum_repair_candidates),
        settings->enable_partial_replan != 0};
    if (!limits.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid repair budgets");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid repair query");
        // Host callbacks can reenter the API; retain inputs independently of their handles.
        const auto owner = volume->value;
        const auto original = path->value;
        auto result = NavigationDynamicReplanner{}.repair(
            *owner, original, convert(query->start), convert(query->goal), *options, limits);
        *output = new RgnNavigationReplan{std::move(result)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_replan_destroy(RgnNavigationReplan* value) {
    delete value;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_replan_info(const RgnNavigationReplan* value,
                                                               RgnReplanInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid repair info");
    const auto& result = value->value;
    output->level = static_cast<uint32_t>(result.level);
    output->status = static_cast<uint32_t>(result.query.status);
    output->rejoin_point_index = result.rejoinPointIndex;
    output->validated_segments = result.validatedSegments;
    output->repair_candidates_evaluated = result.repairCandidatesEvaluated;
    output->reused_path_points = result.reusedPathPoints;
    output->searched_nodes = result.searchedNodes;
    output->has_path = result.query.path.empty() ? 0 : 1;
    output->reserved = 0;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_replan_path(const RgnNavigationReplan* value,
                                                               RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null repaired path output");
    *output = nullptr;
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null repair");
    if (value->value.query.path.empty())
        return fail(RGN_NAVIGATION_NOT_READY, "repair has no path");
    return protect([&] {
        *output = new RgnNavigationPath{value->value.query.path};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_replan_message(const RgnNavigationReplan* value,
                                                                  char* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count) {
    if (!value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null repair");
    return copyText(value->value.query.message, output, capacity, count);
}
}
