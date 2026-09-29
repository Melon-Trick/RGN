#include <beyond_the_stars/engine/persistence/navigation_world_archive.h>
#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/persistence/native_api_archive_internal.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/world/streaming/navigation_chunk_builder.h>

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
namespace {
std::optional<NavigationWorldChunkRecord> record(const BtsNavigationWorldChunkRecord* in) {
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
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_create(BtsNavigationWorldArchive** out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null archive output");
    *out = nullptr;
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationWorldArchive>();
        result->value = std::make_shared<BtsNavigationWorldArchive::State>();
        *out = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_world_archive_destroy(BtsNavigationWorldArchive* archive) {
    delete archive;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_add_chunk(
    BtsNavigationWorldArchive* archive, const BtsNavigationWorldChunkRecord* in) {
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        auto data = record(in);
        return archiveAccepted(data && value.addChunk(std::move(*data)));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_prepare(BtsNavigationWorldArchive* archive,
                                     const BtsNavigationWorldChunkRecord* in,
                                     uint64_t count,
                                     const BtsNavigationChunkBuildSettings* config,
                                     uint32_t rebuild,
                                     BtsNavigationChunkBuildStats* out) {
    if (!validBuffer(in, count) || !validStructure(config, sizeof(*config)) || config->reserved
        || rebuild > 1 || !validStructure(out, sizeof(*out))
        || config->maximum_boundary_voxels_per_chunk > std::numeric_limits<std::size_t>::max()
        || config->maximum_neighbours_per_voxel > std::numeric_limits<std::size_t>::max()
        || config->worker_count > NavigationChunkBuildSettings::maximumWorkerCount)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid preparation settings");
    const NavigationChunkBuildSettings settings{
        config->maximum_connection_gap,
        static_cast<std::size_t>(config->maximum_boundary_voxels_per_chunk),
        static_cast<std::size_t>(config->maximum_neighbours_per_voxel),
        static_cast<std::size_t>(config->worker_count)};
    if (!settings.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid preparation budgets");
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        std::vector<NavigationWorldChunkRecord> records;
        records.reserve(static_cast<std::size_t>(count));
        for (const auto& item : std::span(in, static_cast<std::size_t>(count))) {
            auto data = record(&item);
            if (!data)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk record");
            records.push_back(std::move(*data));
        }
        auto stats = rebuild ? value.rebuildGeneratedChunks(records, settings)
                             : value.addGeneratedChunks(std::move(records), settings);
        if (!stats)
            return fail(BTS_NAVIGATION_BUILD_FAILED, "chunk preparation rejected");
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
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_add_delta(
    BtsNavigationWorldArchive* archive, const BtsNavigationWorldDelta* in) {
    if (!in)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null delta");
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        auto points = coordinates(in->occupied, in->occupied_count);
        if (!points)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid delta coordinates");
        return archiveAccepted(value.addDelta({in->sequence,
                                               in->chunk,
                                               {convert(in->bounds.min), convert(in->bounds.max)},
                                               std::move(*points)}));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_apply_deltas(
    BtsNavigationWorldArchive* archive, BtsNavigationWorldDeltaStats* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid delta stats");
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        auto result = value.applyDeltas();
        *out = {sizeof(*out),
                1,
                result.deltasApplied,
                result.volumesTouched,
                result.voxelsChanged,
                result.hierarchyNodesTouched};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_install(
    const BtsNavigationWorldArchive* archive, BtsNavigationStreaming* stream) {
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        return ownedOperation(stream,
                              [&](auto& system) { return archiveAccepted(value.install(system)); });
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_clear(BtsNavigationWorldArchive* archive) {
    return ownedOperation(archive, [](auto& value) {
        value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_get_info(
    const BtsNavigationWorldArchive* archive, BtsNavigationWorldArchiveInfo* out) {
    if (!validStructure(out, sizeof(*out)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid archive info");
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        *out = {sizeof(*out), 1, value.chunks().size(), value.deltas().size()};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_archive_get_chunk(
    const BtsNavigationWorldArchive* archive, uint64_t index, BtsNavigationWorldChunkRecord* out) {
    if (!out)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null chunk record output");
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        if (index >= value.chunks().size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "chunk index out of range");
        const auto& item = value.chunks()[static_cast<std::size_t>(index)];
        auto chunk = ownChunk(item.data);
        *out = {item.id, item.estimatedBytes, chunk.release()};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_archive_get_delta(const BtsNavigationWorldArchive* archive,
                                       uint64_t index,
                                       BtsNavigationWorldDelta* out,
                                       BtsInt3* points,
                                       uint64_t capacity) {
    if (!out || !validBuffer(points, capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid delta output");
    return ownedOperation(archive, [&](auto& value) -> BtsNavigationStatus {
        if (index >= value.deltas().size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "delta index out of range");
        const auto& item = value.deltas()[static_cast<std::size_t>(index)];
        const auto size = item.occupiedCoordinates.size();
        if (points && capacity < size)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "short delta buffer");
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
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
