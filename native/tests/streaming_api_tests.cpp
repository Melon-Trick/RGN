#include <beyond_the_stars/native_api.h>

#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>

#include "residency_api_contract.h"

namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Host {
    BtsNavigationStreaming* stream{};
    int retained{}, released{}, calls{}, mode{};
    bool reentrantRejected{};
};
void retain(void* value) {
    ++static_cast<Host*>(value)->retained;
}
void release(void* value) {
    ++static_cast<Host*>(value)->released;
}
BtsNavigationStatus load(void* value, BtsNavigationChunkLoadRequest* request) {
    auto& host = *static_cast<Host*>(value);
    ++host.calls;
    host.reentrantRejected =
        bts_navigation_streaming_clear(host.stream) == BTS_NAVIGATION_NOT_READY;
    if (host.mode == 1)
        return BTS_NAVIGATION_BUILD_FAILED;
    BtsNavigationVolumeCreateInfo info = BTS_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    BtsNavigationVolume* volume{};
    if (bts_navigation_volume_create(&info, &volume) != BTS_NAVIGATION_SUCCESS)
        return BTS_NAVIGATION_BUILD_FAILED;
    const BtsNavigationVolume* volumes[]{volume};
    BtsNavigationChunk* chunk{};
    const auto created = bts_navigation_chunk_create(volumes, 1, &chunk);
    bts_navigation_volume_destroy(volume);
    if (created != BTS_NAVIGATION_SUCCESS)
        return created;
    const auto status = bts_navigation_chunk_load_complete(request, chunk);
    if (host.mode == 2)
        (void)bts_navigation_chunk_load_complete(request, chunk);
    bts_navigation_chunk_destroy(chunk); // Completion already retained the payload.
    return status;
}
void run() {
    BtsNavigationEventStream* events{};
    check(bts_navigation_events_create(32, &events) == BTS_NAVIGATION_SUCCESS, "events");
    BtsNavigationStreamingSettings settings{};
    settings.struct_size = sizeof(settings);
    settings.struct_version = 1;
    settings.maximum_loaded_chunks = 1;
    settings.memory_budget_bytes = 4096;
    settings.events = events;
    Host host;
    check(bts_navigation_streaming_create(&settings, &host.stream) == BTS_NAVIGATION_SUCCESS,
          "stream");
    verifyResidencyApi(host.stream,
                       bts_navigation_streaming_residency,
                       bts_navigation_streaming_residency_hint,
                       bts_navigation_streaming_invoker_velocity);
    BtsNavigationChunkLoaderSettings loader{};
    loader.struct_size = sizeof(loader);
    loader.struct_version = 1;
    loader.id = 7;
    loader.bounds = {{0, 0, 0}, {8, 8, 8}};
    loader.estimated_bytes = 1000;
    loader.user_data = &host;
    loader.load = load;
    loader.retain = retain;
    loader.release = release;
    check(bts_navigation_streaming_register_chunk(host.stream, &loader) == BTS_NAVIGATION_SUCCESS,
          "register");
    check(host.retained == 1 && host.released == 0, "loader retention");
    BtsNavigationStreamingInvoker invoker{0, {4, 4, 4}, 1, 2, 0};
    check(bts_navigation_streaming_add_invoker(host.stream, &invoker, &invoker.id)
              == BTS_NAVIGATION_SUCCESS,
          "invoker");
    check(bts_navigation_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS, "load");
    check(host.calls == 1 && host.reentrantRejected, "callback admission");
    BtsNavigationSnapshot* snapshot{};
    check(bts_navigation_streaming_capture_snapshot(host.stream, &snapshot)
              == BTS_NAVIGATION_SUCCESS,
          "capture");
    invoker.position = {9, 4, 4};
    check(bts_navigation_streaming_update_invoker(host.stream, &invoker) == BTS_NAVIGATION_SUCCESS,
          "hysteresis move");
    check(bts_navigation_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS,
          "hysteresis update");
    uint64_t count{}, id{};
    check(bts_navigation_streaming_loaded_chunks(host.stream, &id, 1, &count)
                  == BTS_NAVIGATION_SUCCESS
              && count == 1 && id == 7,
          "retained residency");
    invoker.position = {12, 4, 4};
    check(bts_navigation_streaming_update_invoker(host.stream, &invoker) == BTS_NAVIGATION_SUCCESS,
          "unload move");
    check(bts_navigation_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS, "unload");
    check(bts_navigation_streaming_loaded_chunks(host.stream, nullptr, 0, &count)
                  == BTS_NAVIGATION_SUCCESS
              && count == 0,
          "empty residents");
    invoker.position = {4, 4, 4};
    check(bts_navigation_streaming_update_invoker(host.stream, &invoker) == BTS_NAVIGATION_SUCCESS,
          "reload move");
    for (int mode = 1; mode <= 2; ++mode) {
        host.mode = mode;
        check(bts_navigation_streaming_update(host.stream) == BTS_NAVIGATION_SUCCESS,
              "individual load failure accounting");
        check(bts_navigation_streaming_loaded_chunks(host.stream, nullptr, 0, &count)
                      == BTS_NAVIGATION_SUCCESS
                  && count == 0,
              "failed payload published");
    }
    BtsNavigationStreamingStats stats{};
    stats.struct_size = sizeof(stats);
    stats.struct_version = 1;
    check(bts_navigation_streaming_get_stats(host.stream, &stats) == BTS_NAVIGATION_SUCCESS
              && stats.failed_load_count == 2 && stats.load_count == 1 && stats.unload_count == 1,
          "stats");
    check(bts_navigation_streaming_unregister_chunk(host.stream, 7) == BTS_NAVIGATION_SUCCESS,
          "unregister");
    check(host.released == 1, "callback release");
    bts_navigation_streaming_destroy(host.stream);
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    BtsNavigationPath* path{};
    check(bts_navigation_snapshot_find_path(snapshot, &query, &path) == BTS_NAVIGATION_SUCCESS,
          "snapshot survived unload and close");
    bts_navigation_path_destroy(path);
    bts_navigation_snapshot_destroy(snapshot);
    BtsNavigationEvent output[32]{};
    check(bts_navigation_events_drain(events, output, 32, &count) == BTS_NAVIGATION_SUCCESS
              && count >= 5,
          "stream events");
    for (uint64_t i = 0; i < count; ++i)
        check(output[i].kind == BTS_EVENT_CHUNK, "chunk payload");
    bts_navigation_events_destroy(events);
}
} // namespace
int main() {
    try {
        run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
