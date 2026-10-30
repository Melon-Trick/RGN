#include <rgn/engine/streaming/navigation_streaming_system.h>
#include <rgn/ffi/engine/event_handle.h>  // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/streaming/native_api_streaming_internal.h>
#include <rgn/ffi/world/streaming/native_invoker.h>
#include <rgn/ffi/world/topology/native_api_topology_internal.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/streaming/navigation_chunk.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string_view>
#include <utility>

struct RgnNavigationChunkLoadRequest {
    std::shared_ptr<rgn::NavigationChunk> value;
    bool invalid{};
};

namespace {
using namespace rgn;
using namespace rgn::ffi_detail;

class HostChunkLoader final : private RetainedHostCallback<RgnNavigationChunkLoaderSettings> {
public:
    explicit HostChunkLoader(RgnNavigationChunkLoaderSettings settings)
        : RetainedHostCallback(settings) {}
    std::shared_ptr<NavigationChunk> load() const {
        RgnNavigationChunkLoadRequest request;
        if (settings_.load(settings_.user_data, &request) != RGN_NAVIGATION_SUCCESS
            || request.invalid)
            return {};
        return std::move(request.value);
    }
};
RgnNavigationStatus accepted(bool value) {
    return value ? RGN_NAVIGATION_SUCCESS
                 : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "streaming request rejected");
}
} // namespace

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_invoker_velocity(
    RgnNavigationStreaming* stream, uint64_t id, const RgnVec3* value) {
    return setInvokerVelocity(stream, id, value);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_residency_hint(
    RgnNavigationStreaming* stream, uint64_t id, const RgnNavigationResidencyHint* value) {
    return setResidencyHint(stream, id, value);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_residency(
    RgnNavigationStreaming* stream, const RgnNavigationResidencySettings* value) {
    return configureResidency(stream, value);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_route(const RgnNavigationStreaming* stream,
                               const RgnVec3* start,
                               const RgnVec3* goal,
                               RgnNavigationCoarseRoute** out) {
    if (out)
        *out = nullptr;
    if (!endpoints(start, goal))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid route endpoints");
    return ownedOperation(stream, [&](auto& value) {
        return routeResult(
            out, [&] { return value.routeRegisteredChunks(convert(*start), convert(*goal)); });
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_chunk_create(
    const RgnNavigationVolume* const* volumes, uint64_t count, RgnNavigationChunk** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null chunk output");
    *output = nullptr;
    if (!volumes || count == 0
        || count > std::numeric_limits<std::size_t>::max() / sizeof(*volumes))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid chunk volumes");
    return protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnNavigationChunk>();
        result->value =
            std::make_shared<RgnNavigationChunk::State>(std::make_shared<NavigationChunk>());
        for (uint64_t i = 0; i < count; ++i)
            if (!volumes[i] || !volumes[i]->value
                || !result->value->value->addVolume(volumes[i]->value))
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid or duplicate chunk volume");
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_chunk_destroy(RgnNavigationChunk* chunk) {
    delete chunk;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_chunk_load_complete(
    RgnNavigationChunkLoadRequest* request, const RgnNavigationChunk* chunk) {
    if (!request)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null load request");
    if (request->invalid || request->value || !chunk || !chunk->value
        || chunk->value->value->volumes().empty()) {
        request->invalid = true;
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid or duplicate load completion");
    }
    request->value = chunk->value->value;
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_create(
    const RgnNavigationStreamingSettings* settings, RgnNavigationStreaming** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null streaming output");
    *output = nullptr;
    if (!validStructure(settings, sizeof(*settings)) || settings->reserved != 0
        || settings->maximum_loaded_chunks > std::numeric_limits<std::size_t>::max()
        || settings->memory_budget_bytes > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid streaming settings");
    const NavigationStreamingSettings config{
        static_cast<std::size_t>(settings->maximum_loaded_chunks),
        static_cast<std::size_t>(settings->memory_budget_bytes),
        settings->maximum_connection_gap};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid residency limits");
    return protect([&]() -> RgnNavigationStatus {
        auto result = std::make_unique<RgnNavigationStreaming>();
        result->value = std::make_shared<RgnNavigationStreamingState>(
            config, settings->events ? settings->events->value : nullptr);
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_streaming_destroy(RgnNavigationStreaming* stream) {
    delete stream;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_register_chunk(
    RgnNavigationStreaming* stream, const RgnNavigationChunkLoaderSettings* settings) {
    if (!validStructure(settings, sizeof(*settings)) || !settings->load
        || !validCallbackOwnership(*settings) || settings->id == 0
        || !Aabb{convert(settings->bounds.min), convert(settings->bounds.max)}.valid()
        || settings->estimated_bytes > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid chunk loader");
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        const auto loader = std::make_shared<HostChunkLoader>(*settings);
        return accepted(
            value.registerChunk({settings->id,
                                 Aabb{convert(settings->bounds.min), convert(settings->bounds.max)},
                                 [loader] { return loader->load(); },
                                 static_cast<std::size_t>(settings->estimated_bytes)}));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_unregister_chunk(RgnNavigationStreaming* stream, uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        return accepted(value.unregisterChunk(id));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_add_invoker(RgnNavigationStreaming* stream,
                                     const RgnNavigationStreamingInvoker* invoker,
                                     uint64_t* output) {
    return addInvoker(stream, invoker, output);
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_update_invoker(
    RgnNavigationStreaming* stream, const RgnNavigationStreamingInvoker* invoker) {
    return updateInvoker(stream, invoker);
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_remove_invoker(RgnNavigationStreaming* stream, uint64_t id) {
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        return accepted(value.removeInvoker(id));
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_streaming_update(RgnNavigationStreaming* stream) {
    return ownedOperation(stream, [](auto& value) -> RgnNavigationStatus {
        return value.update() ? RGN_NAVIGATION_SUCCESS
                              : fail(RGN_NAVIGATION_BUILD_FAILED, "streaming publication failed");
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_clear(RgnNavigationStreaming* stream) {
    return ownedOperation(stream, [](auto& value) -> RgnNavigationStatus {
        value.clear();
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_get_stats(
    const RgnNavigationStreaming* stream, RgnNavigationStreamingStats* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid streaming stats");
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        const auto s = value.stats();
        *output = {sizeof(*output),
                   RGN_NATIVE_STRUCT_VERSION_1,
                   s.registeredChunks,
                   s.loadedChunks,
                   s.loadedVolumes,
                   s.estimatedLoadedBytes,
                   s.loadCount,
                   s.unloadCount,
                   s.failedLoadCount};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_loaded_chunks(
    const RgnNavigationStreaming* stream, uint64_t* output, uint64_t capacity, uint64_t* count) {
    if (!count || (!output && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid loaded chunk output");
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        const auto ids = value.loadedChunkIds();
        *count = ids.size();
        if (!output && capacity == 0)
            return RGN_NAVIGATION_SUCCESS;
        if (capacity < ids.size())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "loaded chunk buffer too short");
        std::copy(ids.begin(), ids.end(), output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_streaming_capture_snapshot(
    const RgnNavigationStreaming* stream, RgnNavigationSnapshot** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null snapshot output");
    *output = nullptr;
    return ownedOperation(stream, [&](auto& value) -> RgnNavigationStatus {
        auto result = std::make_unique<RgnNavigationSnapshot>();
        result->value = value.registry().captureSnapshot();
        if (!result->value)
            return fail(RGN_NAVIGATION_INTERNAL_ERROR, "streaming snapshot unavailable");
        *output = result.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
