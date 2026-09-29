#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_data_converter.h>
#include <beyond_the_stars/planning/tactical/navigation_tactical_reasoning.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsTacticalResult {
    std::shared_ptr<const Volume> source;
    TacticalBuildResult value;
};
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_create(const BtsSpatialQueries* source,
                               const BtsTacticalSettings* settings,
                               BtsTacticalResult** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null tactical output");
    *output = nullptr;
    if (!source || !source->value || !validStructure(settings, sizeof(*settings))
        || settings->reserved || settings->build_visibility > 1
        || settings->maximum_enumerated_voxels > std::numeric_limits<std::size_t>::max()
        || settings->maximum_regions > std::numeric_limits<std::size_t>::max()
        || settings->maximum_visibility_pairs > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tactical construction input");
    return protect([&] {
        const auto owner = source->value;
        const TacticalBuildSettings config{
            static_cast<std::size_t>(settings->maximum_enumerated_voxels),
            static_cast<std::size_t>(settings->maximum_regions),
            static_cast<std::size_t>(settings->maximum_visibility_pairs),
            settings->build_visibility != 0};
        auto result = NavigationTacticalReasoning{}.build(*owner, config);
        *output = new BtsTacticalResult{owner, std::move(result)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_tactical_destroy(BtsTacticalResult* result) {
    delete result;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tactical_info(const BtsTacticalResult* result,
                                                                 BtsTacticalInfo* output) {
    if (!result || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tactical info");
    output->status = static_cast<uint32_t>(result->value.status);
    output->reserved = 0;
    output->volume = result->value.data.volume;
    output->revision = result->value.data.volumeRevision;
    output->region_count = result->value.data.regions.size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tactical_message(const BtsTacticalResult* result,
                                                                    char* output,
                                                                    uint64_t capacity,
                                                                    uint64_t* count) {
    if (!result)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null tactical result");
    return copyText(result->value.message, output, capacity, count);
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_tactical_region(const BtsTacticalResult* result,
                                                                   uint64_t index,
                                                                   BtsTacticalRegion* output) {
    if (!result || index >= result->value.data.regions.size()
        || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tactical region");
    const auto& region = result->value.data.regions[static_cast<std::size_t>(index)];
    output->id = region.id;
    output->reserved = 0;
    output->reserved2 = 0;
    output->bounds = {convert(region.bounds.min), convert(region.bounds.max)};
    output->center = convert(region.center);
    output->voxel_count = region.voxelCount;
    output->adjacent_count = region.adjacent.size();
    output->visible_count = region.visible.size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_region_indices(const BtsTacticalResult* result,
                                       uint64_t index,
                                       uint32_t visible,
                                       uint64_t first,
                                       uint64_t count,
                                       uint32_t* output) {
    if (!result || index >= result->value.data.regions.size() || visible > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tactical edges");
    const auto& region = result->value.data.regions[static_cast<std::size_t>(index)];
    const auto& values = visible ? region.visible : region.adjacent;
    return copyRange(
        std::span<const uint32_t>(values), first, count, output, [](uint32_t id) { return id; });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_tactical_find_best(const BtsTacticalResult* result,
                                  const BtsTacticalQuery* query,
                                  BtsTacticalCandidate* output,
                                  uint64_t capacity,
                                  uint64_t* count) {
    if (!result || !count || !validStructure(query, sizeof(*query)) || query->reserved
        || query->visibility > BTS_VISIBILITY_PREFER_HIDDEN
        || !validBuffer(query->observers, query->observer_count) || !validBuffer(output, capacity)
        || capacity < std::min(query->maximum_results,
                               static_cast<uint64_t>(result->value.data.regions.size()))
        || query->maximum_results > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tactical ranking input");
    if (!result->value)
        return fail(BTS_NAVIGATION_NOT_READY, "tactical construction did not succeed");
    if (result->source->id() != result->value.data.volume
        || result->source->revision() != result->value.data.volumeRevision)
        return fail(BTS_NAVIGATION_NOT_READY, "tactical source generation is stale");
    return protect([&]() -> BtsNavigationStatus {
        TacticalQuery config;
        config.origin = convert(query->origin);
        config.visibility = static_cast<VisibilityPreference>(query->visibility);
        config.distanceWeight = query->distance_weight;
        config.visibilityWeight = query->visibility_weight;
        config.spaceWeight = query->space_weight;
        config.maximumResults = static_cast<std::size_t>(query->maximum_results);
        config.observers.reserve(static_cast<std::size_t>(query->observer_count));
        for (const auto point :
             std::span(query->observers, static_cast<std::size_t>(query->observer_count)))
            config.observers.push_back(convert(point));
        if (!config.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid tactical ranking policy");
        const auto candidates =
            NavigationTacticalReasoning{}.findBest(*result->source, result->value.data, config);
        const auto status = copyRange(std::span<const TacticalCandidate>(candidates),
                                      0,
                                      candidates.size(),
                                      output,
                                      [](const auto& candidate) -> BtsTacticalCandidate {
                                          return {candidate.region,
                                                  0,
                                                  convert(candidate.position),
                                                  candidate.score,
                                                  candidate.visibleObserverCount};
                                      });
        *count = candidates.size();
        return status;
    });
}
}
