#include <rgn/engine/persistence/navigation_world_archive.h>
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/copy_range.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/world/persistence/native_api_archive_internal.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/world/streaming/navigation_chunk_builder.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
std::optional<NavigationWorldChunkRecord> record(const RgnNavigationWorldChunkRecord* in) {
    if (!in || !in->data || !in->data->value
        || in->estimated_bytes > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    NavigationWorldChunkRecord result{
        in->id, static_cast<std::size_t>(in->estimated_bytes), in->data->value->value};
    if (!result.valid())
        return std::nullopt;
    return result;
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_create(RgnNavigationWorldArchive** out) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null archive output");
    *out = nullptr;
    return protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnNavigationWorldArchive>();
        result->value = std::make_shared<RgnNavigationWorldArchive::State>();
        *out = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_world_archive_destroy(RgnNavigationWorldArchive* archive) {
    delete archive;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_add_chunk(
    RgnNavigationWorldArchive* archive, const RgnNavigationWorldChunkRecord* in) {
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        auto data = record(in);
        return archiveAccepted(data && value.addChunk(std::move(*data)));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_prepare(RgnNavigationWorldArchive* archive,
                                     const RgnNavigationWorldChunkRecord* in,
                                     uint64_t count,
                                     const RgnNavigationChunkBuildSettings* config,
                                     uint32_t rebuild,
                                     RgnNavigationChunkBuildStats* out) {
    if (!validBuffer(in, count) || !validStructure(config, sizeof(*config)) || config->reserved
        || rebuild > 1 || !validStructure(out, sizeof(*out))
        || config->maximum_boundary_voxels_per_chunk > std::numeric_limits<std::size_t>::max()
        || config->maximum_neighbours_per_voxel > std::numeric_limits<std::size_t>::max()
        || config->worker_count > NavigationChunkBuildSettings::maximumWorkerCount)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid preparation settings");
    const NavigationChunkBuildSettings settings{
        config->maximum_connection_gap,
        static_cast<std::size_t>(config->maximum_boundary_voxels_per_chunk),
        static_cast<std::size_t>(config->maximum_neighbours_per_voxel),
        static_cast<std::size_t>(config->worker_count)};
    if (!settings.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid preparation budgets");
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        std::vector<NavigationWorldChunkRecord> records;
        records.reserve(static_cast<std::size_t>(count));
        for (const auto& item : std::span(in, static_cast<std::size_t>(count))) {
            auto data = record(&item);
            if (!data)
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid chunk record");
            records.push_back(std::move(*data));
        }
        auto stats = rebuild ? value.rebuildGeneratedChunks(records, settings)
                             : value.addGeneratedChunks(std::move(records), settings);
        if (!stats)
            return fail(RGN_NAVIGATION_BUILD_FAILED, "chunk preparation rejected");
        *out = {sizeof(*out),
                1,
                stats->chunks,
                stats->chunksEvaluated,
                stats->chunksRebuilt,
                stats->chunksReused,
                stats->volumes,
                stats->boundaryVoxels,
                stats->connections,
                stats->spatialBuckets,
                stats->candidatePairsTested,
                stats->workersUsed};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_add_delta(
    RgnNavigationWorldArchive* archive, const RgnNavigationWorldDelta* in) {
    if (!in)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null delta");
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        auto points = coordinates(in->occupied, in->occupied_count);
        if (!points)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid delta coordinates");
        return archiveAccepted(value.addDelta({in->sequence,
                                               in->chunk,
                                               {convert(in->bounds.min), convert(in->bounds.max)},
                                               std::move(*points)}));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_apply_deltas(
    RgnNavigationWorldArchive* archive, RgnNavigationWorldDeltaStats* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid delta stats");
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        auto result = value.applyDeltas();
        *out = {sizeof(*out),
                1,
                result.deltasApplied,
                result.volumesTouched,
                result.voxelsChanged,
                result.hierarchyNodesTouched};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_install(
    const RgnNavigationWorldArchive* archive, RgnNavigationStreaming* stream) {
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        return ownedOperation(stream,
                              [&](auto& system) { return archiveAccepted(value.install(system)); });
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_clear(RgnNavigationWorldArchive* archive) {
    return ownedOperation(archive, [](auto& value) {
        value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_get_info(
    const RgnNavigationWorldArchive* archive, RgnNavigationWorldArchiveInfo* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid archive info");
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        *out = {sizeof(*out), 1, value.chunks().size(), value.deltas().size()};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_archive_get_chunk(
    const RgnNavigationWorldArchive* archive, uint64_t index, RgnNavigationWorldChunkRecord* out) {
    if (!out)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null chunk record output");
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        if (index >= value.chunks().size())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "chunk index out of range");
        const auto& item = value.chunks()[static_cast<std::size_t>(index)];
        auto chunk = ownChunk(item.data);
        *out = {item.id, item.estimatedBytes, chunk.release()};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_archive_get_delta(const RgnNavigationWorldArchive* archive,
                                       uint64_t index,
                                       RgnNavigationWorldDelta* out,
                                       RgnInt3* points,
                                       uint64_t capacity) {
    if (!out || !validBuffer(points, capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid delta output");
    return ownedOperation(archive, [&](auto& value) -> RgnNavigationStatus {
        if (index >= value.deltas().size())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "delta index out of range");
        const auto& item = value.deltas()[static_cast<std::size_t>(index)];
        const auto size = item.occupiedCoordinates.size();
        if (points && capacity < size)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "short delta buffer");
        if (points)
            for (std::size_t i = 0; i < size; ++i) {
                const auto& p = item.occupiedCoordinates[i];
                points[i] = {p.x, p.y, p.z};
            }
        *out = {item.sequence,
                item.chunk,
                {convert(item.bounds.min), convert(item.bounds.max)},
                size,
                points};
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
