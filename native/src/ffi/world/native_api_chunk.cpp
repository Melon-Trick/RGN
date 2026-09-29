#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/persistence/native_api_archive_internal.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_get_info(const BtsNavigationChunk* chunk,
                                                                  BtsNavigationChunkInfo* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk info");
    return ownedOperation(chunk, [&](auto& value) -> BtsNavigationStatus {
        BtsNavigationChunkInfo result{};
        result.struct_size = sizeof(result);
        result.struct_version = 1;
        result.volume_count = value->volumes().size();
        result.boundary_count = value->boundaryVoxels().size();
        if (auto bounds = value->bounds()) {
            result.has_bounds = 1;
            result.bounds = {convert(bounds->min), convert(bounds->max)};
        }
        *out = result;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_get_volume(const BtsNavigationChunk* chunk,
                                                                    uint64_t index,
                                                                    BtsNavigationVolume** out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null volume output");
    *out = nullptr;
    return ownedOperation(chunk, [&](auto& value) -> BtsNavigationStatus {
        if (index >= value->volumes().size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "volume index out of range");
        auto result = std::make_unique<BtsNavigationVolume>();
        result->value = value->volumes()[static_cast<std::size_t>(index)];
        *out = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_add_volume(BtsNavigationChunk* chunk, const BtsNavigationVolume* volume) {
    if (!volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume");
    return ownedOperation(chunk, [&](auto& value) -> BtsNavigationStatus {
        return archiveAccepted(value->addVolume(volume->value));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_clear_volumes(BtsNavigationChunk* chunk) {
    return ownedOperation(chunk, [](auto& value) {
        value->clearVolumes();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_set_boundaries(
    BtsNavigationChunk* chunk, const BtsNavigationChunkBoundaryVoxel* in, uint64_t count) {
    if (!validBuffer(in, count))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid boundary buffer");
    return ownedOperation(chunk, [&](auto& value) -> BtsNavigationStatus {
        std::vector<ChunkBoundaryVoxel> result;
        result.reserve(static_cast<std::size_t>(count));
        for (const auto& item : std::span(in, static_cast<std::size_t>(count))) {
            if (item.layer > 255 || item.boundary_faces > 63 || item.navigable > 1 || item.reserved
                || item.volume_index > std::numeric_limits<std::size_t>::max()
                || !validBuffer(item.adjacent, item.adjacency_count))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid boundary entry");
            ChunkBoundaryVoxel voxel{item.spatial_code,
                                     static_cast<std::size_t>(item.volume_index),
                                     static_cast<uint8_t>(item.layer),
                                     {},
                                     item.navigable != 0,
                                     static_cast<uint8_t>(item.boundary_faces)};
            voxel.adjacentChunkVoxels.reserve(static_cast<std::size_t>(item.adjacency_count));
            for (const auto& adjacent :
                 std::span(item.adjacent, static_cast<std::size_t>(item.adjacency_count)))
                voxel.adjacentChunkVoxels.push_back({adjacent.volume, adjacent.spatial_code});
            result.push_back(std::move(voxel));
        }
        return archiveAccepted(value->setBoundaryVoxels(std::move(result)));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_get_boundary(const BtsNavigationChunk* chunk,
                                  uint64_t index,
                                  BtsNavigationChunkBoundaryVoxel* out,
                                  BtsNavigationChunkAdjacentVoxel* adjacent,
                                  uint64_t capacity) {
    if (!out || !validBuffer(adjacent, capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid boundary output");
    return ownedOperation(chunk, [&](auto& value) -> BtsNavigationStatus {
        if (index >= value->boundaryVoxels().size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "boundary index out of range");
        const auto& item = value->boundaryVoxels()[static_cast<std::size_t>(index)];
        const auto size = item.adjacentChunkVoxels.size();
        if (adjacent && capacity < size)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "short adjacency buffer");
        if (adjacent)
            for (std::size_t i = 0; i < size; ++i)
                adjacent[i] = {item.adjacentChunkVoxels[i].volume,
                               item.adjacentChunkVoxels[i].spatialCode};
        *out = {item.spatialCode,
                item.volumeIndex,
                item.layer,
                item.boundaryFaces,
                item.navigable ? 1U : 0U,
                0,
                size,
                adjacent};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_chunk_replace_occupied(BtsNavigationChunk* chunk,
                                      const BtsAabb* area,
                                      const BtsInt3* in,
                                      uint64_t count,
                                      BtsNavigationChunkUpdateStats* out) {
    if (!area || !Aabb{convert(area->min), convert(area->max)}.valid()
        || !validStructure(out, sizeof(*out)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk update");
    return ownedOperation(chunk, [&](auto& value) -> BtsNavigationStatus {
        auto points = coordinates(in, count);
        if (!points)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid coordinates");
        auto result = value->replaceOccupied({convert(area->min), convert(area->max)}, *points);
        *out = {sizeof(*out),
                1,
                result.volumesTouched,
                result.voxelsChanged,
                result.hierarchyNodesTouched};
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
