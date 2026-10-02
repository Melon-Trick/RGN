#include <rgn/native_api.h>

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
    RgnNavigationStreaming* stream{};
    int retained{}, released{}, calls{}, mode{};
    bool reentrantRejected{};
};
void retain(void* value) {
    ++static_cast<Host*>(value)->retained;
}
void release(void* value) {
    ++static_cast<Host*>(value)->released;
}
RgnNavigationStatus load(void* value, RgnNavigationChunkLoadRequest* request) {
    auto& host = *static_cast<Host*>(value);
    ++host.calls;
    host.reentrantRejected =
        rgn_navigation_streaming_clear(host.stream) == RGN_NAVIGATION_NOT_READY;
    if (host.mode == 1)
        return RGN_NAVIGATION_BUILD_FAILED;
    RgnNavigationVolumeCreateInfo info = RGN_NAVIGATION_VOLUME_CREATE_INFO_INIT;
    info.bounds = {{0, 0, 0}, {8, 8, 8}};
    info.voxel_size = 1;
    RgnNavigationVolume* volume{};
    if (rgn_navigation_volume_create(&info, &volume) != RGN_NAVIGATION_SUCCESS)
        return RGN_NAVIGATION_BUILD_FAILED;
    const RgnNavigationVolume* volumes[]{volume};
    RgnNavigationChunk* chunk{};
    const auto created = rgn_navigation_chunk_create(volumes, 1, &chunk);
    rgn_navigation_volume_destroy(volume);
    if (created != RGN_NAVIGATION_SUCCESS)
        return created;
    const auto status = rgn_navigation_chunk_load_complete(request, chunk);
    if (host.mode == 2)
        (void)rgn_navigation_chunk_load_complete(request, chunk);
    rgn_navigation_chunk_destroy(chunk); // Completion already retained the payload.
    return status;
}
void run() {
    RgnNavigationEventStream* events{};
    check(rgn_navigation_events_create(32, &events) == RGN_NAVIGATION_SUCCESS, "events");
    RgnNavigationStreamingSettings settings{};
    settings.struct_size = sizeof(settings);
    settings.struct_version = 1;
    settings.maximum_loaded_chunks = 1;
    settings.memory_budget_bytes = 4096;
    settings.events = events;
    Host host;
    check(rgn_navigation_streaming_create(&settings, &host.stream) == RGN_NAVIGATION_SUCCESS,
          "stream");
    verifyResidencyApi(host.stream,
                       rgn_navigation_streaming_residency,
                       rgn_navigation_streaming_residency_hint,
                       rgn_navigation_streaming_invoker_velocity);
    RgnNavigationChunkLoaderSettings loader{};
    loader.struct_size = sizeof(loader);
    loader.struct_version = 1;
    loader.id = 7;
    loader.bounds = {{0, 0, 0}, {8, 8, 8}};
    loader.estimated_bytes = 1000;
    loader.user_data = &host;
    loader.load = load;
    loader.retain = retain;
    loader.release = release;
    check(rgn_navigation_streaming_register_chunk(host.stream, &loader) == RGN_NAVIGATION_SUCCESS,
          "register");
    check(host.retained == 1 && host.released == 0, "loader retention");
    RgnNavigationStreamingInvoker invoker{0, {4, 4, 4}, 1, 2, 0};
    check(rgn_navigation_streaming_add_invoker(host.stream, &invoker, &invoker.id)
              == RGN_NAVIGATION_SUCCESS,
          "invoker");
    check(rgn_navigation_streaming_update(host.stream) == RGN_NAVIGATION_SUCCESS, "load");
    check(host.calls == 1 && host.reentrantRejected, "callback admission");
    RgnNavigationSnapshot* snapshot{};
    check(rgn_navigation_streaming_capture_snapshot(host.stream, &snapshot)
              == RGN_NAVIGATION_SUCCESS,
          "capture");
    invoker.position = {9, 4, 4};
    check(rgn_navigation_streaming_update_invoker(host.stream, &invoker) == RGN_NAVIGATION_SUCCESS,
          "hysteresis move");
    check(rgn_navigation_streaming_update(host.stream) == RGN_NAVIGATION_SUCCESS,
          "hysteresis update");
    uint64_t count{}, id{};
    check(rgn_navigation_streaming_loaded_chunks(host.stream, &id, 1, &count)
                  == RGN_NAVIGATION_SUCCESS
              && count == 1 && id == 7,
          "retained residency");
    invoker.position = {12, 4, 4};
    check(rgn_navigation_streaming_update_invoker(host.stream, &invoker) == RGN_NAVIGATION_SUCCESS,
          "unload move");
    check(rgn_navigation_streaming_update(host.stream) == RGN_NAVIGATION_SUCCESS, "unload");
    check(rgn_navigation_streaming_loaded_chunks(host.stream, nullptr, 0, &count)
                  == RGN_NAVIGATION_SUCCESS
              && count == 0,
          "empty residents");
    invoker.position = {4, 4, 4};
    check(rgn_navigation_streaming_update_invoker(host.stream, &invoker) == RGN_NAVIGATION_SUCCESS,
          "reload move");
    for (int mode = 1; mode <= 2; ++mode) {
        host.mode = mode;
        check(rgn_navigation_streaming_update(host.stream) == RGN_NAVIGATION_SUCCESS,
              "individual load failure accounting");
        check(rgn_navigation_streaming_loaded_chunks(host.stream, nullptr, 0, &count)
                      == RGN_NAVIGATION_SUCCESS
                  && count == 0,
              "failed payload published");
    }
    RgnNavigationStreamingStats stats{};
    stats.struct_size = sizeof(stats);
    stats.struct_version = 1;
    check(rgn_navigation_streaming_get_stats(host.stream, &stats) == RGN_NAVIGATION_SUCCESS
              && stats.failed_load_count == 2 && stats.load_count == 1 && stats.unload_count == 1,
          "stats");
    check(rgn_navigation_streaming_unregister_chunk(host.stream, 7) == RGN_NAVIGATION_SUCCESS,
          "unregister");
    check(host.released == 1, "callback release");
    rgn_navigation_streaming_destroy(host.stream);
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    query.start = {1.5F, 1.5F, 1.5F};
    query.goal = {6.5F, 6.5F, 6.5F};
    RgnNavigationPath* path{};
    check(rgn_navigation_snapshot_find_path(snapshot, &query, &path) == RGN_NAVIGATION_SUCCESS,
          "snapshot survived unload and close");
    rgn_navigation_path_destroy(path);
    rgn_navigation_snapshot_destroy(snapshot);
    RgnNavigationEvent output[32]{};
    check(rgn_navigation_events_drain(events, output, 32, &count) == RGN_NAVIGATION_SUCCESS
              && count >= 5,
          "stream events");
    for (uint64_t i = 0; i < count; ++i)
        check(output[i].kind == RGN_EVENT_CHUNK, "chunk payload");
    rgn_navigation_events_destroy(events);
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
