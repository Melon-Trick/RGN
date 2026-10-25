#include <rgn/engine/persistence/navigation_world_archive.h>
#include <rgn/engine/persistence/world_archive_setup.h>
#include <rgn/native_api.h>
#include <rgn/world/streaming/chunk_setup.h>

#include <algorithm>
#include <cstring>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <stdint.h>
#include <string>
#include <vector>

namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
template <class T>
T descriptor() {
    T result{};
    result.struct_size = sizeof(T);
    result.struct_version = 1;
    return result;
}
struct Bytes {
    std::vector<uint8_t> bytes;
    std::size_t cursor{};
    RgnNavigationWorldArchive* archive{};
    bool reject{};
    bool reentrantRejected{};
};
RgnNavigationStatus write(void* user, const uint8_t* data, uint64_t count) {
    auto& state = *static_cast<Bytes*>(user);
    if (state.archive)
        state.reentrantRejected =
            rgn_navigation_world_archive_clear(state.archive) == RGN_NAVIGATION_NOT_READY;
    if (state.reject)
        return RGN_NAVIGATION_BUILD_FAILED;
    state.bytes.insert(state.bytes.end(), data, data + count);
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus read(void* user, uint8_t* data, uint64_t capacity, uint64_t* count) {
    auto& state = *static_cast<Bytes*>(user);
    if (state.reject)
        return RGN_NAVIGATION_BUILD_FAILED;
    const auto size = std::min(
        {static_cast<std::size_t>(capacity), state.bytes.size() - state.cursor, std::size_t{3}});
    std::memcpy(data, state.bytes.data() + state.cursor, size);
    state.cursor += size;
    *count = size;
    return RGN_NAVIGATION_SUCCESS;
}
void run() {
    const auto policy =
        rgn::chunkBuildSettings([](auto& c) { c.workerCount(1).maximumConnectionGap(.25F); });
    check(policy.workerCount == 1 && policy.maximumConnectionGap == .25F,
          "native fluent build configuration");
    const auto limitsPolicy = rgn::worldArchiveLimits([](auto& c) {
        c.maximumChunks(7).chunkLimits(rgn::chunkLimits([](auto& k) { k.maximumVolumes(3); }));
    });
    check(limitsPolicy.maximumChunks == 7 && limitsPolicy.chunkLimits.maximumVolumes == 3,
          "nested native limits configuration");
    RgnNavigationVolumeCreateInfo volumeConfig = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    volumeConfig.bounds = {{0, 0, 0}, {8, 8, 8}};
    volumeConfig.voxel_size = 1;
    RgnNavigationVolume* volume{};
    check(rgn_navigation_volume_create(&volumeConfig, &volume) == 0, "create volume");
    const RgnNavigationVolume* volumes[]{volume};
    RgnNavigationChunk* chunk{};
    check(rgn_navigation_chunk_create(volumes, 1, &chunk) == 0, "create chunk");
    rgn_navigation_volume_destroy(volume);
    RgnNavigationChunkAdjacentVoxel adjacency{77, 123};
    RgnNavigationChunkBoundaryVoxel boundary{0, 0, 0, 1, 1, 0, 1, &adjacency};
    check(rgn_navigation_chunk_set_boundaries(chunk, &boundary, 1) == 0, "boundary set");
    auto invalidBoundary = boundary;
    invalidBoundary.reserved = 1;
    check(rgn_navigation_chunk_set_boundaries(chunk, &invalidBoundary, 1) != 0,
          "reserved boundary rejected");
    RgnNavigationChunkBoundaryVoxel copied{};
    check(rgn_navigation_chunk_get_boundary(chunk, 0, &copied, nullptr, 0) == 0
              && copied.adjacency_count == 1,
          "boundary metadata");
    RgnNavigationChunkAdjacentVoxel adjacent{};
    check(rgn_navigation_chunk_get_boundary(chunk, 0, &copied, &adjacent, 0) != 0
              && adjacent.volume == 0,
          "short buffer unchanged");
    check(rgn_navigation_chunk_get_boundary(chunk, 0, &copied, &adjacent, 1) == 0
              && adjacent.volume == 77 && adjacent.spatial_code == 123,
          "adjacency copy");
    Bytes chunkBytes;
    auto output = descriptor<RgnNavigationWriteStream>();
    output.user_data = &chunkBytes;
    output.write = write;
    check(rgn_navigation_chunk_write(chunk, &output) == 0, "chunk write");
    auto limits = descriptor<RgnNavigationChunkLimits>();
    limits.maximum_volumes = 1024;
    limits.maximum_boundary_voxels = 1'000'000;
    limits.maximum_adjacency_entries = 4'000'000;
    limits.maximum_voxel_count = 67'108'864;
    limits.maximum_occupied_voxel_count = 16'777'216;
    auto input = descriptor<RgnNavigationReadStream>();
    input.data = chunkBytes.bytes.data();
    input.data_size = chunkBytes.bytes.size();
    RgnNavigationChunk* decoded{};
    check(rgn_navigation_chunk_read(&input, &limits, &decoded) == 0, "chunk read");
    check(rgn_navigation_chunk_get_boundary(decoded, 0, &copied, &adjacent, 1) == 0
              && adjacent.volume == 77,
          "codec preserves boundaries");
    rgn_navigation_chunk_destroy(decoded);
    RgnNavigationWorldArchive* archive{};
    check(rgn_navigation_world_archive_create(&archive) == 0, "create archive");
    RgnNavigationWorldChunkRecord record{5, 1024, chunk};
    check(rgn_navigation_world_archive_add_chunk(archive, &record) == 0, "add chunk");
    RgnInt3 coordinate{1, 1, 1};
    RgnNavigationWorldDelta delta{1, 5, volumeConfig.bounds, 1, &coordinate};
    check(rgn_navigation_world_archive_add_delta(archive, &delta) == 0, "add delta");
    RgnNavigationWorldDelta copy{};
    check(rgn_navigation_world_archive_get_delta(archive, 0, &copy, nullptr, 0) == 0
              && copy.occupied_count == 1,
          "delta metadata");
    RgnInt3 point{};
    check(rgn_navigation_world_archive_get_delta(archive, 0, &copy, &point, 1) == 0 && point.x == 1,
          "delta coordinates");
    auto deltaStats = descriptor<RgnNavigationWorldDeltaStats>();
    check(rgn_navigation_world_archive_apply_deltas(archive, &deltaStats) == 0
              && deltaStats.deltas_applied == 1 && deltaStats.voxels_changed == 1,
          "apply delta");
    Bytes bytes;
    bytes.archive = archive;
    output.user_data = &bytes;
    check(rgn_navigation_world_archive_write(archive, &output) == 0 && bytes.reentrantRejected,
          "write and reject reentrant mutation");
    bytes.reject = true;
    check(rgn_navigation_world_archive_write(archive, &output) != 0, "write error propagation");
    bytes.reject = false;
    // Existing C++ codec must read the same bytes, with no host translation.
    std::string text(reinterpret_cast<const char*>(bytes.bytes.data()), bytes.bytes.size());
    std::istringstream stream(text);
    auto native = rgn::NavigationWorldArchive::deserialize(stream);
    check(native && native->chunks().size() == 1 && native->deltas().size() == 1,
          "native codec parity");
    std::ostringstream nativeOutput;
    check(native->serialize(nativeOutput) && nativeOutput.str() == text,
          "byte exact native roundtrip");
    auto worldLimits = descriptor<RgnNavigationWorldArchiveLimits>();
    worldLimits.maximum_archive_bytes = 1 << 20;
    worldLimits.maximum_chunks = 10;
    worldLimits.maximum_deltas = 10;
    worldLimits.maximum_delta_voxels = 100;
    worldLimits.chunk_limits = limits;
    input.data = nullptr;
    input.data_size = 0;
    input.read = read;
    input.user_data = &bytes;
    RgnNavigationWorldArchive* restored{};
    check(rgn_navigation_world_archive_read(&input, &worldLimits, &restored) == 0,
          "three byte short reads");
    rgn_navigation_world_archive_destroy(restored);
    input.read = nullptr;
    input.data = bytes.bytes.data();
    input.data_size = bytes.bytes.size();
    bytes.bytes.back() ^= 1;
    check(rgn_navigation_world_archive_read(&input, &worldLimits, &restored) != 0 && !restored,
          "checksum rejection");
    bytes.bytes.back() ^= 1;
    --input.data_size;
    check(rgn_navigation_world_archive_read(&input, &worldLimits, &restored) != 0 && !restored,
          "truncated payload rejection");
    ++input.data_size;
    worldLimits.maximum_archive_bytes = 8;
    check(rgn_navigation_world_archive_read(&input, &worldLimits, &restored) != 0,
          "allocation limit rejection");
    // Native archive owner can close while a returned chunk remains usable.
    RgnNavigationWorldChunkRecord retained{};
    check(rgn_navigation_world_archive_get_chunk(archive, 0, &retained) == 0, "retain chunk");
    rgn_navigation_world_archive_destroy(archive);
    rgn_navigation_chunk_destroy(chunk);
    auto info = descriptor<RgnNavigationChunkInfo>();
    check(rgn_navigation_chunk_get_info(retained.data, &info) == 0 && info.volume_count == 1,
          "retained payload");
    check(rgn_navigation_chunk_get_volume(retained.data, 0, &volume) == 0, "retain volume");
    check(rgn_navigation_chunk_clear_volumes(retained.data) == 0, "clear chunk");
    check(rgn_navigation_chunk_add_volume(retained.data, volume) == 0, "restore volume");
    rgn_navigation_volume_destroy(volume);
    check(rgn_navigation_world_archive_create(&archive) == 0, "generated archive");
    record.data = retained.data;
    auto settings = descriptor<RgnNavigationChunkBuildSettings>();
    settings.maximum_connection_gap = .001F;
    settings.maximum_boundary_voxels_per_chunk = 1000000;
    settings.maximum_neighbours_per_voxel = 3;
    settings.worker_count = 1;
    auto stats = descriptor<RgnNavigationChunkBuildStats>();
    check(rgn_navigation_world_archive_prepare(archive, &record, 1, &settings, 0, &stats) == 0
              && stats.chunks == 1,
          "prepare");
    auto badRecord = record;
    badRecord.id = 9;
    check(rgn_navigation_world_archive_prepare(archive, &badRecord, 1, &settings, 1, &stats) != 0,
          "unknown replacement rejected");
    auto archiveInfo = descriptor<RgnNavigationWorldArchiveInfo>();
    check(rgn_navigation_world_archive_get_info(archive, &archiveInfo) == 0
              && archiveInfo.chunk_count == 1,
          "failed preparation preserves generation");
    check(rgn_navigation_world_archive_prepare(archive, &record, 1, &settings, 1, &stats) == 0,
          "rebuild");
    auto streamingConfig = descriptor<RgnNavigationStreamingSettings>();
    streamingConfig.maximum_loaded_chunks = 10;
    streamingConfig.memory_budget_bytes = 100000;
    RgnNavigationStreaming* streaming{};
    check(rgn_navigation_streaming_create(&streamingConfig, &streaming) == 0, "streaming");
    check(rgn_navigation_world_archive_install(archive, streaming) == 0, "install archive loaders");
    rgn_navigation_world_archive_destroy(archive);
    rgn_navigation_chunk_destroy(retained.data);
    RgnNavigationStreamingInvoker invoker{0, {4, 4, 4}, 1, 2, 0};
    check(rgn_navigation_streaming_add_invoker(streaming, &invoker, &invoker.id) == 0
              && rgn_navigation_streaming_update(streaming) == 0,
          "load after archive destruction");
    auto streamingStats = descriptor<RgnNavigationStreamingStats>();
    check(rgn_navigation_streaming_get_stats(streaming, &streamingStats) == 0
              && streamingStats.loaded_chunks == 1,
          "installed payload retained");
    rgn_navigation_streaming_destroy(streaming);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "archive API contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
