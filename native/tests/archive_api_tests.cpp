#include <beyond_the_stars/engine/persistence/navigation_world_archive.h>
#include <beyond_the_stars/engine/persistence/world_archive_setup.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/world/streaming/chunk_setup.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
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
    BtsNavigationWorldArchive* archive{};
    bool reject{};
    bool reentrantRejected{};
};
BtsNavigationStatus write(void* user, const uint8_t* data, uint64_t count) {
    auto& state = *static_cast<Bytes*>(user);
    if (state.archive)
        state.reentrantRejected =
            bts_navigation_world_archive_clear(state.archive) == BTS_NAVIGATION_NOT_READY;
    if (state.reject)
        return BTS_NAVIGATION_BUILD_FAILED;
    state.bytes.insert(state.bytes.end(), data, data + count);
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus read(void* user, uint8_t* data, uint64_t capacity, uint64_t* count) {
    auto& state = *static_cast<Bytes*>(user);
    if (state.reject)
        return BTS_NAVIGATION_BUILD_FAILED;
    const auto size = std::min(
        {static_cast<std::size_t>(capacity), state.bytes.size() - state.cursor, std::size_t{3}});
    std::memcpy(data, state.bytes.data() + state.cursor, size);
    state.cursor += size;
    *count = size;
    return BTS_NAVIGATION_SUCCESS;
}
void run() {
    const auto policy = beyond_the_stars::chunkBuildSettings(
        [](auto& c) { c.workerCount(1).maximumConnectionGap(.25F); });
    check(policy.workerCount == 1 && policy.maximumConnectionGap == .25F,
          "native fluent build configuration");
    const auto limitsPolicy = beyond_the_stars::worldArchiveLimits([](auto& c) {
        c.maximumChunks(7).chunkLimits(
            beyond_the_stars::chunkLimits([](auto& k) { k.maximumVolumes(3); }));
    });
    check(limitsPolicy.maximumChunks == 7 && limitsPolicy.chunkLimits.maximumVolumes == 3,
          "nested native limits configuration");
    BtsNavigationVolumeCreateInfo volumeConfig = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    volumeConfig.bounds = {{0, 0, 0}, {8, 8, 8}};
    volumeConfig.voxel_size = 1;
    BtsNavigationVolume* volume{};
    check(bts_navigation_volume_create(&volumeConfig, &volume) == 0, "create volume");
    const BtsNavigationVolume* volumes[]{volume};
    BtsNavigationChunk* chunk{};
    check(bts_navigation_chunk_create(volumes, 1, &chunk) == 0, "create chunk");
    bts_navigation_volume_destroy(volume);
    BtsNavigationChunkAdjacentVoxel adjacency{77, 123};
    BtsNavigationChunkBoundaryVoxel boundary{0, 0, 0, 1, 1, 0, 1, &adjacency};
    check(bts_navigation_chunk_set_boundaries(chunk, &boundary, 1) == 0, "boundary set");
    auto invalidBoundary = boundary;
    invalidBoundary.reserved = 1;
    check(bts_navigation_chunk_set_boundaries(chunk, &invalidBoundary, 1) != 0,
          "reserved boundary rejected");
    BtsNavigationChunkBoundaryVoxel copied{};
    check(bts_navigation_chunk_get_boundary(chunk, 0, &copied, nullptr, 0) == 0
              && copied.adjacency_count == 1,
          "boundary metadata");
    BtsNavigationChunkAdjacentVoxel adjacent{};
    check(bts_navigation_chunk_get_boundary(chunk, 0, &copied, &adjacent, 0) != 0
              && adjacent.volume == 0,
          "short buffer unchanged");
    check(bts_navigation_chunk_get_boundary(chunk, 0, &copied, &adjacent, 1) == 0
              && adjacent.volume == 77 && adjacent.spatial_code == 123,
          "adjacency copy");
    Bytes chunkBytes;
    auto output = descriptor<BtsNavigationWriteStream>();
    output.user_data = &chunkBytes;
    output.write = write;
    check(bts_navigation_chunk_write(chunk, &output) == 0, "chunk write");
    auto limits = descriptor<BtsNavigationChunkLimits>();
    limits.maximum_volumes = 1024;
    limits.maximum_boundary_voxels = 1'000'000;
    limits.maximum_adjacency_entries = 4'000'000;
    limits.maximum_voxel_count = 67'108'864;
    limits.maximum_occupied_voxel_count = 16'777'216;
    auto input = descriptor<BtsNavigationReadStream>();
    input.data = chunkBytes.bytes.data();
    input.data_size = chunkBytes.bytes.size();
    BtsNavigationChunk* decoded{};
    check(bts_navigation_chunk_read(&input, &limits, &decoded) == 0, "chunk read");
    check(bts_navigation_chunk_get_boundary(decoded, 0, &copied, &adjacent, 1) == 0
              && adjacent.volume == 77,
          "codec preserves boundaries");
    bts_navigation_chunk_destroy(decoded);
    BtsNavigationWorldArchive* archive{};
    check(bts_navigation_world_archive_create(&archive) == 0, "create archive");
    BtsNavigationWorldChunkRecord record{5, 1024, chunk};
    check(bts_navigation_world_archive_add_chunk(archive, &record) == 0, "add chunk");
    BtsInt3 coordinate{1, 1, 1};
    BtsNavigationWorldDelta delta{1, 5, volumeConfig.bounds, 1, &coordinate};
    check(bts_navigation_world_archive_add_delta(archive, &delta) == 0, "add delta");
    BtsNavigationWorldDelta copy{};
    check(bts_navigation_world_archive_get_delta(archive, 0, &copy, nullptr, 0) == 0
              && copy.occupied_count == 1,
          "delta metadata");
    BtsInt3 point{};
    check(bts_navigation_world_archive_get_delta(archive, 0, &copy, &point, 1) == 0 && point.x == 1,
          "delta coordinates");
    auto deltaStats = descriptor<BtsNavigationWorldDeltaStats>();
    check(bts_navigation_world_archive_apply_deltas(archive, &deltaStats) == 0
              && deltaStats.deltas_applied == 1 && deltaStats.voxels_changed == 1,
          "apply delta");
    Bytes bytes;
    bytes.archive = archive;
    output.user_data = &bytes;
    check(bts_navigation_world_archive_write(archive, &output) == 0 && bytes.reentrantRejected,
          "write and reject reentrant mutation");
    bytes.reject = true;
    check(bts_navigation_world_archive_write(archive, &output) != 0, "write error propagation");
    bytes.reject = false;
    // Existing C++ codec must read the same bytes, with no host translation.
    std::string text(reinterpret_cast<const char*>(bytes.bytes.data()), bytes.bytes.size());
    std::istringstream stream(text);
    auto native = beyond_the_stars::NavigationWorldArchive::deserialize(stream);
    check(native && native->chunks().size() == 1 && native->deltas().size() == 1,
          "native codec parity");
    std::ostringstream nativeOutput;
    check(native->serialize(nativeOutput) && nativeOutput.str() == text,
          "byte exact native roundtrip");
    auto worldLimits = descriptor<BtsNavigationWorldArchiveLimits>();
    worldLimits.maximum_archive_bytes = 1 << 20;
    worldLimits.maximum_chunks = 10;
    worldLimits.maximum_deltas = 10;
    worldLimits.maximum_delta_voxels = 100;
    worldLimits.chunk_limits = limits;
    input.data = nullptr;
    input.data_size = 0;
    input.read = read;
    input.user_data = &bytes;
    BtsNavigationWorldArchive* restored{};
    check(bts_navigation_world_archive_read(&input, &worldLimits, &restored) == 0,
          "three byte short reads");
    bts_navigation_world_archive_destroy(restored);
    input.read = nullptr;
    input.data = bytes.bytes.data();
    input.data_size = bytes.bytes.size();
    bytes.bytes.back() ^= 1;
    check(bts_navigation_world_archive_read(&input, &worldLimits, &restored) != 0 && !restored,
          "checksum rejection");
    bytes.bytes.back() ^= 1;
    --input.data_size;
    check(bts_navigation_world_archive_read(&input, &worldLimits, &restored) != 0 && !restored,
          "truncated payload rejection");
    ++input.data_size;
    worldLimits.maximum_archive_bytes = 8;
    check(bts_navigation_world_archive_read(&input, &worldLimits, &restored) != 0,
          "allocation limit rejection");
    // Native archive owner can close while a returned chunk remains usable.
    BtsNavigationWorldChunkRecord retained{};
    check(bts_navigation_world_archive_get_chunk(archive, 0, &retained) == 0, "retain chunk");
    bts_navigation_world_archive_destroy(archive);
    bts_navigation_chunk_destroy(chunk);
    auto info = descriptor<BtsNavigationChunkInfo>();
    check(bts_navigation_chunk_get_info(retained.data, &info) == 0 && info.volume_count == 1,
          "retained payload");
    check(bts_navigation_chunk_get_volume(retained.data, 0, &volume) == 0, "retain volume");
    check(bts_navigation_chunk_clear_volumes(retained.data) == 0, "clear chunk");
    check(bts_navigation_chunk_add_volume(retained.data, volume) == 0, "restore volume");
    bts_navigation_volume_destroy(volume);
    check(bts_navigation_world_archive_create(&archive) == 0, "generated archive");
    record.data = retained.data;
    auto settings = descriptor<BtsNavigationChunkBuildSettings>();
    settings.maximum_connection_gap = .001F;
    settings.maximum_boundary_voxels_per_chunk = 1000000;
    settings.maximum_neighbours_per_voxel = 3;
    settings.worker_count = 1;
    auto stats = descriptor<BtsNavigationChunkBuildStats>();
    check(bts_navigation_world_archive_prepare(archive, &record, 1, &settings, 0, &stats) == 0
              && stats.chunks == 1,
          "prepare");
    auto badRecord = record;
    badRecord.id = 9;
    check(bts_navigation_world_archive_prepare(archive, &badRecord, 1, &settings, 1, &stats) != 0,
          "unknown replacement rejected");
    auto archiveInfo = descriptor<BtsNavigationWorldArchiveInfo>();
    check(bts_navigation_world_archive_get_info(archive, &archiveInfo) == 0
              && archiveInfo.chunk_count == 1,
          "failed preparation preserves generation");
    check(bts_navigation_world_archive_prepare(archive, &record, 1, &settings, 1, &stats) == 0,
          "rebuild");
    auto streamingConfig = descriptor<BtsNavigationStreamingSettings>();
    streamingConfig.maximum_loaded_chunks = 10;
    streamingConfig.memory_budget_bytes = 100000;
    BtsNavigationStreaming* streaming{};
    check(bts_navigation_streaming_create(&streamingConfig, &streaming) == 0, "streaming");
    check(bts_navigation_world_archive_install(archive, streaming) == 0, "install archive loaders");
    bts_navigation_world_archive_destroy(archive);
    bts_navigation_chunk_destroy(retained.data);
    BtsNavigationStreamingInvoker invoker{0, {4, 4, 4}, 1, 2, 0};
    check(bts_navigation_streaming_add_invoker(streaming, &invoker, &invoker.id) == 0
              && bts_navigation_streaming_update(streaming) == 0,
          "load after archive destruction");
    auto streamingStats = descriptor<BtsNavigationStreamingStats>();
    check(bts_navigation_streaming_get_stats(streaming, &streamingStats) == 0
              && streamingStats.loaded_chunks == 1,
          "installed payload retained");
    bts_navigation_streaming_destroy(streaming);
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
