#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/dynamic/navigation_dynamic_replanner.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsNavigationReplan {
    NavigationReplanResult value;
};
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_volume_repair(const BtsNavigationVolume* volume,
                             const BtsNavigationPath* path,
                             const BtsNavigationPathQuery* query,
                             const BtsReplanSettings* settings,
                             BtsNavigationReplan** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null repair output");
    *output = nullptr;
    if (!volume || !volume->value || !path || !validStructure(settings, sizeof(*settings))
        || settings->reserved || settings->enable_partial_replan > 1
        || settings->maximum_validated_segments > std::numeric_limits<std::size_t>::max()
        || settings->maximum_repair_candidates > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid repair input");
    const NavigationReplanSettings limits{
        static_cast<std::size_t>(settings->maximum_validated_segments),
        static_cast<std::size_t>(settings->maximum_repair_candidates),
        settings->enable_partial_replan != 0};
    if (!limits.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid repair budgets");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid repair query");
        // Host callbacks can reenter the API; retain inputs independently of their handles.
        const auto owner = volume->value;
        const auto original = path->value;
        auto result = NavigationDynamicReplanner{}.repair(
            *owner, original, convert(query->start), convert(query->goal), *options, limits);
        *output = new BtsNavigationReplan{std::move(result)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_replan_destroy(BtsNavigationReplan* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_replan_info(const BtsNavigationReplan* value,
                                                               BtsReplanInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid repair info");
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
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_replan_path(const BtsNavigationReplan* value,
                                                               BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null repaired path output");
    *output = nullptr;
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null repair");
    if (value->value.query.path.empty())
        return fail(BTS_NAVIGATION_NOT_READY, "repair has no path");
    return protect([&] {
        *output = new BtsNavigationPath{value->value.query.path};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_replan_message(const BtsNavigationReplan* value,
                                                                  char* output,
                                                                  uint64_t capacity,
                                                                  uint64_t* count) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null repair");
    return copyText(value->value.query.message, output, capacity, count);
}
}
