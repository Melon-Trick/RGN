#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_api_topology_internal.h>
#include <beyond_the_stars/ffi/native_api_streaming_internal.h>
#include <beyond_the_stars/ffi/owned_operation.h>
#include <beyond_the_stars/ffi/retained_host_callback.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>

struct BtsNavigationChunkLoadRequest {
    std::shared_ptr<beyond_the_stars::NavigationChunk> value;
    bool invalid{};
};

namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

class HostChunkLoader final : private RetainedHostCallback<BtsNavigationChunkLoaderSettings> {
public:
    explicit HostChunkLoader(BtsNavigationChunkLoaderSettings settings)
        : RetainedHostCallback(settings) {}
    std::shared_ptr<NavigationChunk> load() const {
        BtsNavigationChunkLoadRequest request;
        if (settings_.load(settings_.user_data, &request) != BTS_NAVIGATION_SUCCESS
            || request.invalid)
            return {};
        return std::move(request.value);
    }
};
BtsNavigationStatus accepted(bool value) {
    return value ? BTS_NAVIGATION_SUCCESS
                 : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "streaming request rejected");
}
bool validInvoker(const BtsNavigationStreamingInvoker* in, bool addition) {
    return in && in->reserved == 0 && (addition ? in->id == 0 : in->id != 0)
           && NavigationInvoker{1, convert(in->position), in->load_radius, in->unload_radius}
                  .valid();
}
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_route(const BtsNavigationStreaming* stream,
                               const BtsVec3* start,
                               const BtsVec3* goal,
                               BtsNavigationCoarseRoute** out) {
    if (out)
        *out = nullptr;
    if (!endpoints(start, goal))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid route endpoints");
    return ownedOperation(stream, [&](auto& value) {
        return routeResult(
            out, [&] { return value.routeRegisteredChunks(convert(*start), convert(*goal)); });
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_create(
    const BtsNavigationVolume* const* volumes, uint64_t count, BtsNavigationChunk** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null chunk output");
    *output = nullptr;
    if (!volumes || count == 0
        || count > std::numeric_limits<std::size_t>::max() / sizeof(*volumes))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk volumes");
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationChunk>();
        result->value =
            std::make_shared<BtsNavigationChunk::State>(std::make_shared<NavigationChunk>());
        for (uint64_t i = 0; i < count; ++i)
            if (!volumes[i] || !volumes[i]->value
                || !result->value->value->addVolume(volumes[i]->value))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid or duplicate chunk volume");
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_chunk_destroy(BtsNavigationChunk* chunk) {
    delete chunk;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_chunk_load_complete(
    BtsNavigationChunkLoadRequest* request, const BtsNavigationChunk* chunk) {
    if (!request)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null load request");
    if (request->invalid || request->value || !chunk || !chunk->value
        || chunk->value->value->volumes().empty()) {
        request->invalid = true;
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid or duplicate load completion");
    }
    request->value = chunk->value->value;
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_create(
    const BtsNavigationStreamingSettings* settings, BtsNavigationStreaming** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null streaming output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || settings->reserved != 0
        || settings->maximum_loaded_chunks > std::numeric_limits<std::size_t>::max()
        || settings->memory_budget_bytes > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid streaming settings");
    const NavigationStreamingSettings config{
        static_cast<std::size_t>(settings->maximum_loaded_chunks),
        static_cast<std::size_t>(settings->memory_budget_bytes),
        settings->maximum_connection_gap};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid residency limits");
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationStreaming>();
        result->value = std::make_shared<BtsNavigationStreamingState>(
            config, settings->events ? settings->events->value : nullptr);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_streaming_destroy(BtsNavigationStreaming* stream) {
    delete stream;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_register_chunk(
    BtsNavigationStreaming* stream, const BtsNavigationChunkLoaderSettings* settings) {
    if (!validStructure(settings, sizeof(*settings)) || !settings->load
        || !validCallbackOwnership(*settings) || settings->id == 0
        || !Aabb{convert(settings->bounds.min), convert(settings->bounds.max)}.valid()
        || settings->estimated_bytes > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid chunk loader");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        const auto loader = std::make_shared<HostChunkLoader>(*settings);
        return accepted(
            value.registerChunk({settings->id,
                                 Aabb{convert(settings->bounds.min), convert(settings->bounds.max)},
                                 [loader] { return loader->load(); },
                                 static_cast<std::size_t>(settings->estimated_bytes)}));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_unregister_chunk(BtsNavigationStreaming* stream, uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        return accepted(value.unregisterChunk(id));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_add_invoker(BtsNavigationStreaming* stream,
                                     const BtsNavigationStreamingInvoker* invoker,
                                     uint64_t* output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null invoker output");
    *output = 0;
    if (!validInvoker(invoker, true))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid invoker");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        auto id = value.addInvoker(
            convert(invoker->position), invoker->load_radius, invoker->unload_radius);
        if (!id)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invoker rejected");
        *output = *id;
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_update_invoker(
    BtsNavigationStreaming* stream, const BtsNavigationStreamingInvoker* invoker) {
    if (!validInvoker(invoker, false))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid invoker");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        return accepted(value.updateInvoker({invoker->id,
                                             convert(invoker->position),
                                             invoker->load_radius,
                                             invoker->unload_radius}));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_remove_invoker(BtsNavigationStreaming* stream, uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        return accepted(value.removeInvoker(id));
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_streaming_update(BtsNavigationStreaming* stream) {
    return ownedOperation(stream, [](auto& value) -> BtsNavigationStatus {
        return value.update() ? BTS_NAVIGATION_SUCCESS
                              : fail(BTS_NAVIGATION_BUILD_FAILED, "streaming publication failed");
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_clear(BtsNavigationStreaming* stream) {
    return ownedOperation(stream, [](auto& value) -> BtsNavigationStatus {
        value.clear();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_get_stats(
    const BtsNavigationStreaming* stream, BtsNavigationStreamingStats* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid streaming stats");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        const auto s = value.stats();
        *output = {sizeof(*output),
                   BTS_NATIVE_STRUCT_VERSION_1,
                   s.registeredChunks,
                   s.loadedChunks,
                   s.loadedVolumes,
                   s.estimatedLoadedBytes,
                   s.loadCount,
                   s.unloadCount,
                   s.failedLoadCount};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_loaded_chunks(
    const BtsNavigationStreaming* stream, uint64_t* output, uint64_t capacity, uint64_t* count) {
    if (!count || (!output && capacity))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid loaded chunk output");
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        const auto ids = value.loadedChunkIds();
        *count = ids.size();
        if (!output && capacity == 0)
            return BTS_NAVIGATION_SUCCESS;
        if (capacity < ids.size())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "loaded chunk buffer too short");
        std::copy(ids.begin(), ids.end(), output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_streaming_capture_snapshot(
    const BtsNavigationStreaming* stream, BtsNavigationSnapshot** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null snapshot output");
    *output = nullptr;
    return ownedOperation(stream, [&](auto& value) -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationSnapshot>();
        result->value = value.registry().captureSnapshot();
        if (!result->value)
            return fail(BTS_NAVIGATION_INTERNAL_ERROR, "streaming snapshot unavailable");
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
