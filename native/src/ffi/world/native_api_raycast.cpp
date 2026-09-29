#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_raycaster.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
struct BtsRaycastResult {
    MultiChunkRaycastHit value;
};
struct BtsConeCastResult {
    MultiChunkConeCastResult value;
};
namespace {
std::optional<std::vector<std::shared_ptr<const Volume>>>
sourcesFrom(const BtsSpatialQueries* const* sources, uint64_t count) {
    if (!validBuffer(sources, count))
        return std::nullopt;
    std::vector<std::shared_ptr<const Volume>> values;
    values.reserve(static_cast<std::size_t>(count));
    for (const auto* source : std::span(sources, static_cast<std::size_t>(count))) {
        if (!source || !source->value)
            return std::nullopt;
        values.push_back(source->value);
    }
    return values;
}
BtsVolumeVoxel voxel(VolumeId volume, Int3 cell) {
    return {volume, {cell.x, cell.y, cell.z}, 0};
}
bool validRay(const BtsRaycastQuery* query) {
    return validStructure(query, sizeof(*query)) && query->collect_traversal <= 1;
}
bool validCone(const BtsConeCastQuery* query) {
    return validStructure(query, sizeof(*query))
           && query->maximum_results <= std::numeric_limits<std::size_t>::max();
}
Cone cone(const BtsConeCastQuery& query) {
    return {
        convert(query.origin), convert(query.direction), query.length, query.half_angle_radians};
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_spatial_trace(const BtsSpatialQueries* source,
                                                                 const BtsRaycastQuery* query,
                                                                 BtsRaycastResult** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null ray result output");
    *output = nullptr;
    if (!source || !source->value || !validRay(query))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ray input");
    return protect([&] {
        auto result = std::make_unique<BtsRaycastResult>();
        auto& hit = result->value;
        static_cast<RaycastHit&>(hit) = NavigationRaycaster::trace(*source->value,
                                                                   convert(query->start),
                                                                   convert(query->end),
                                                                   query->radius,
                                                                   query->collect_traversal != 0);
        if (hit.blocked)
            hit.volume = source->value->id();
        hit.multiChunkTraversal.reserve(hit.traversal.size());
        for (auto cell : hit.traversal)
            hit.multiChunkTraversal.push_back({source->value->id(), cell});
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_trace_many(const BtsSpatialQueries* const* sources,
                                  uint64_t count,
                                  const BtsRaycastQuery* query,
                                  BtsRaycastResult** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null ray result output");
    *output = nullptr;
    if (!validRay(query))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ray query");
    return protect([&]() -> BtsNavigationStatus {
        const auto values = sourcesFrom(sources, count);
        if (!values)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ray sources");
        *output = new BtsRaycastResult{
            NavigationMultiChunkRaycaster::trace(*values,
                                                 convert(query->start),
                                                 convert(query->end),
                                                 query->radius,
                                                 query->collect_traversal != 0)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_raycast_destroy(BtsRaycastResult* result) {
    delete result;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_raycast_info(const BtsRaycastResult* result,
                                                                BtsRaycastInfo* output) {
    if (!result || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ray info output");
    const auto& value = result->value;
    *output = {sizeof(*output),
               BTS_NATIVE_STRUCT_VERSION_1,
               value.blocked ? 1U : 0U,
               value.fraction,
               convert(value.position),
               convert(value.normal),
               {value.voxel.x, value.voxel.y, value.voxel.z},
               0,
               value.visitedVoxelCount,
               value.volume,
               value.multiChunkTraversal.size(),
               value.traversal.size()};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_raycast_traversal(const BtsRaycastResult* result,
                                                                     uint32_t hit_only,
                                                                     uint64_t first,
                                                                     uint64_t count,
                                                                     BtsVolumeVoxel* output) {
    if (!result || hit_only > 1)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ray traversal selection");
    const auto& hit = result->value;
    if (hit_only) {
        // A scalar clear ray still owns a traversal; its source is retained in the qualified array.
        const auto volume =
            hit.volume
                ? hit.volume
                : (hit.multiChunkTraversal.empty() ? 0 : hit.multiChunkTraversal.front().volume);
        return copyRange(
            std::span<const Int3>(hit.traversal), first, count, output, [volume](Int3 cell) {
                return voxel(volume, cell);
            });
    }
    return copyRange(std::span<const MultiChunkTraversalVoxel>(hit.multiChunkTraversal),
                     first,
                     count,
                     output,
                     [](const auto& cell) { return voxel(cell.volume, cell.voxel); });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_spatial_cone(const BtsSpatialQueries* source,
                                                                const BtsConeCastQuery* query,
                                                                BtsConeCastResult** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null cone result output");
    *output = nullptr;
    if (!source || !source->value || !validCone(query))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid cone input");
    return protect([&] {
        const auto local = castCone(
            *source->value, cone(*query), static_cast<std::size_t>(query->maximum_results));
        auto result = std::make_unique<BtsConeCastResult>();
        result->value.testedVoxelCount = local.testedVoxelCount;
        result->value.truncated = local.truncated;
        result->value.occupiedVoxels.reserve(local.occupiedVoxels.size());
        for (auto cell : local.occupiedVoxels)
            result->value.occupiedVoxels.push_back({source->value->id(), cell});
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_cone_many(const BtsSpatialQueries* const* sources,
                                 uint64_t count,
                                 const BtsConeCastQuery* query,
                                 BtsConeCastResult** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null cone result output");
    *output = nullptr;
    if (!validCone(query))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid cone query");
    return protect([&]() -> BtsNavigationStatus {
        const auto values = sourcesFrom(sources, count);
        if (!values)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid cone sources");
        *output = new BtsConeCastResult{NavigationMultiChunkConeCaster::cast(
            *values, cone(*query), static_cast<std::size_t>(query->maximum_results))};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_cone_destroy(BtsConeCastResult* result) {
    delete result;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_cone_info(const BtsConeCastResult* result,
                                                             BtsConeCastInfo* output) {
    if (!result || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid cone info output");
    const auto& value = result->value;
    *output = {sizeof(*output),
               BTS_NATIVE_STRUCT_VERSION_1,
               value.testedVoxelCount,
               value.occupiedVoxels.size(),
               value.truncated ? 1U : 0U,
               0};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_cone_voxels(const BtsConeCastResult* result,
                                                               uint64_t first,
                                                               uint64_t count,
                                                               BtsVolumeVoxel* output) {
    if (!result)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid cone result");
    return copyRange(std::span<const ConeVoxel>(result->value.occupiedVoxels),
                     first,
                     count,
                     output,
                     [](const auto& cell) { return voxel(cell.volume, cell.voxel); });
}
}
