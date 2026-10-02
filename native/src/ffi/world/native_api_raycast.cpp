#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/world/raycasting/navigation_multi_chunk_cone_caster.h>
#include <rgn/world/raycasting/navigation_multi_chunk_raycaster.h>
#include <rgn/world/raycasting/navigation_raycaster.h>
#include <rgn/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
struct RgnRaycastResult {
    MultiChunkRaycastHit value;
};
struct RgnConeCastResult {
    MultiChunkConeCastResult value;
};
namespace {
std::optional<std::vector<std::shared_ptr<const Volume>>>
sourcesFrom(const RgnSpatialQueries* const* sources, uint64_t count) {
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
RgnVolumeVoxel voxel(VolumeId volume, Int3 cell) {
    return {volume, {cell.x, cell.y, cell.z}, 0};
}
bool validRay(const RgnRaycastQuery* query) {
    return validStructure(query, sizeof(*query)) && query->collect_traversal <= 1;
}
bool validCone(const RgnConeCastQuery* query) {
    return validStructure(query, sizeof(*query))
           && query->maximum_results <= std::numeric_limits<std::size_t>::max();
}
Cone cone(const RgnConeCastQuery& query) {
    return {
        convert(query.origin), convert(query.direction), query.length, query.half_angle_radians};
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_spatial_trace(const RgnSpatialQueries* source,
                                                                 const RgnRaycastQuery* query,
                                                                 RgnRaycastResult** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null ray result output");
    *output = nullptr;
    if (!source || !source->value || !validRay(query))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid ray input");
    return protect([&] {
        auto result = std::make_unique<RgnRaycastResult>();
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
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_trace_many(const RgnSpatialQueries* const* sources,
                                  uint64_t count,
                                  const RgnRaycastQuery* query,
                                  RgnRaycastResult** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null ray result output");
    *output = nullptr;
    if (!validRay(query))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid ray query");
    return protect([&]() -> RgnNavigationStatus {
        const auto values = sourcesFrom(sources, count);
        if (!values)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid ray sources");
        *output = new RgnRaycastResult{
            NavigationMultiChunkRaycaster::trace(*values,
                                                 convert(query->start),
                                                 convert(query->end),
                                                 query->radius,
                                                 query->collect_traversal != 0)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_raycast_destroy(RgnRaycastResult* result) {
    delete result;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_raycast_info(const RgnRaycastResult* result,
                                                                RgnRaycastInfo* output) {
    if (!result || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid ray info output");
    const auto& value = result->value;
    *output = {sizeof(*output),
               RGN_NATIVE_STRUCT_VERSION_1,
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
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_raycast_traversal(const RgnRaycastResult* result,
                                                                     uint32_t hit_only,
                                                                     uint64_t first,
                                                                     uint64_t count,
                                                                     RgnVolumeVoxel* output) {
    if (!result || hit_only > 1)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid ray traversal selection");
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
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_spatial_cone(const RgnSpatialQueries* source,
                                                                const RgnConeCastQuery* query,
                                                                RgnConeCastResult** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null cone result output");
    *output = nullptr;
    if (!source || !source->value || !validCone(query))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cone input");
    return protect([&] {
        const auto local = castCone(
            *source->value, cone(*query), static_cast<std::size_t>(query->maximum_results));
        auto result = std::make_unique<RgnConeCastResult>();
        result->value.testedVoxelCount = local.testedVoxelCount;
        result->value.truncated = local.truncated;
        result->value.occupiedVoxels.reserve(local.occupiedVoxels.size());
        for (auto cell : local.occupiedVoxels)
            result->value.occupiedVoxels.push_back({source->value->id(), cell});
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_cone_many(const RgnSpatialQueries* const* sources,
                                 uint64_t count,
                                 const RgnConeCastQuery* query,
                                 RgnConeCastResult** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null cone result output");
    *output = nullptr;
    if (!validCone(query))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cone query");
    return protect([&]() -> RgnNavigationStatus {
        const auto values = sourcesFrom(sources, count);
        if (!values)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cone sources");
        *output = new RgnConeCastResult{NavigationMultiChunkConeCaster::cast(
            *values, cone(*query), static_cast<std::size_t>(query->maximum_results))};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_cone_destroy(RgnConeCastResult* result) {
    delete result;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_cone_info(const RgnConeCastResult* result,
                                                             RgnConeCastInfo* output) {
    if (!result || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cone info output");
    const auto& value = result->value;
    *output = {sizeof(*output),
               RGN_NATIVE_STRUCT_VERSION_1,
               value.testedVoxelCount,
               value.occupiedVoxels.size(),
               value.truncated ? 1U : 0U,
               0};
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_cone_voxels(const RgnConeCastResult* result,
                                                               uint64_t first,
                                                               uint64_t count,
                                                               RgnVolumeVoxel* output) {
    if (!result)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid cone result");
    return copyRange(std::span<const ConeVoxel>(result->value.occupiedVoxels),
                     first,
                     count,
                     output,
                     [](const auto& cell) { return voxel(cell.volume, cell.voxel); });
}
}
