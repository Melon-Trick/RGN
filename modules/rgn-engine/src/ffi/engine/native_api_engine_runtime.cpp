#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace rgn::ffi_detail {
namespace {

RgnNavigationEngineRequestState convertRequestState(NavigationEngineRequestState state) noexcept {
    switch (state) {
        case NavigationEngineRequestState::invalid:
            return RGN_NAVIGATION_ENGINE_REQUEST_INVALID;
        case NavigationEngineRequestState::queued:
            return RGN_NAVIGATION_ENGINE_REQUEST_QUEUED;
        case NavigationEngineRequestState::running:
            return RGN_NAVIGATION_ENGINE_REQUEST_RUNNING;
        case NavigationEngineRequestState::succeeded:
            return RGN_NAVIGATION_ENGINE_REQUEST_SUCCEEDED;
        case NavigationEngineRequestState::failed:
            return RGN_NAVIGATION_ENGINE_REQUEST_FAILED;
        case NavigationEngineRequestState::cancelled:
            return RGN_NAVIGATION_ENGINE_REQUEST_CANCELLED;
    }
    return RGN_NAVIGATION_ENGINE_REQUEST_INVALID;
}

void copyStart(const NavigationStartResult& result, RgnNavigationEngineStartInfo& output) noexcept {
    output.request_id = result.request;
    output.path_status = convertPathStatus(result.pathStatus);
}

} // namespace
} // namespace rgn::ffi_detail

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_async(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* agent,
                                     const RgnVec3* currentPosition,
                                     const RgnVec3* destination,
                                     RgnNavigationEngineRequest** outputRequest) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!outputRequest)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output Engine request is null");
    *outputRequest = nullptr;
    if (!engine || !engine->value || !agent || !currentPosition || !destination
        || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid asynchronous Engine request");
    return protect([&]() -> RgnNavigationStatus {
        // Prepare the C owner before native publication: allocation refusal must not strand
        // an accepted replacement whose observer could not be returned to the caller.
        auto output = std::make_unique<RgnNavigationEngineRequest>();
        NavigationEngineRequest request = engine->value->navigateAsync(
            agentHandle(*agent), convert(*currentPosition), convert(*destination));
        if (!request.valid())
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "asynchronous Engine request was rejected");
        output->value = std::move(request);
        *outputRequest = output.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_through(RgnNavigationEngine* engine,
                                       const RgnNavigationEngineHandle* agent,
                                       const RgnVec3* currentPosition,
                                       const RgnVec3* destinations,
                                       uint64_t destinationCount,
                                       RgnNavigationEngineStartInfo* outputStart) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !currentPosition || !destinations
        || destinationCount == 0 || destinationCount > std::numeric_limits<std::size_t>::max()
        || !agentHandle(*agent).valid() || !validStructure(outputStart, engineStartInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Engine waypoint request");
    return protect([&]() -> RgnNavigationStatus {
        std::vector<Vec3> converted;
        converted.reserve(static_cast<std::size_t>(destinationCount));
        for (uint64_t index = 0; index < destinationCount; ++index)
            converted.push_back(convert(destinations[index]));
        const NavigationStartResult result = engine->value->navigateThrough(
            agentHandle(*agent), convert(*currentPosition), converted);
        copyStart(result, *outputStart);
        const RgnNavigationStatus status = convertEngineStatus(result.status);
        return status == RGN_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "Engine waypoint request failed"
                                                 : result.message);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_append_destination(RgnNavigationEngine* engine,
                                         const RgnNavigationEngineHandle* agent,
                                         const RgnVec3* destination) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !destination || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid appended Engine destination");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->appendDestination(agentHandle(*agent), convert(*destination))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "Engine destination append failed");
    });
}

void RGN_NATIVE_CALL rgn_navigation_engine_request_destroy(RgnNavigationEngineRequest* request) {
    delete request;
}

uint64_t RGN_NATIVE_CALL
rgn_navigation_engine_request_id(const RgnNavigationEngineRequest* request) {
    return request ? request->value.id() : 0;
}

RgnNavigationEngineRequestState RGN_NATIVE_CALL
rgn_navigation_engine_request_state(const RgnNavigationEngineRequest* request) {
    return request ? rgn::ffi_detail::convertRequestState(request->value.state())
                   : RGN_NAVIGATION_ENGINE_REQUEST_INVALID;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_request_cancel(RgnNavigationEngineRequest* request) {
    using namespace rgn::ffi_detail;
    if (!request)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Engine request");
    return request->value.cancel()
               ? RGN_NAVIGATION_SUCCESS
               : fail(RGN_NAVIGATION_NOT_READY, "Engine request can no longer be cancelled");
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_request_wait(
    const RgnNavigationEngineRequest* request, uint64_t timeoutMilliseconds) {
    using namespace rgn::ffi_detail;
    if (!request
        || timeoutMilliseconds > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Engine request wait");
    return protect([&]() -> RgnNavigationStatus {
        return request->value.waitFor(std::chrono::milliseconds(timeoutMilliseconds))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_NOT_READY, "Engine request wait elapsed");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_request_get_result(
    const RgnNavigationEngineRequest* request, RgnNavigationEngineStartInfo* outputStart) {
    using namespace rgn::ffi_detail;
    if (!request || !validStructure(outputStart, engineStartInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Engine request result output");
    return protect([&]() -> RgnNavigationStatus {
        // The result owns its diagnostic string. Copy before writing caller storage; a refused
        // observation must not alter either that output or the retained terminal result.
        const auto result = request->value.result();
        if (!result)
            return fail(RGN_NAVIGATION_NOT_READY, "Engine request result is not available");
        copyStart(*result, *outputStart);
        const RgnNavigationStatus status = convertEngineStatus(result->status);
        return status == RGN_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result->message.empty() ? "asynchronous Engine navigation failed"
                                                  : result->message);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_notify_changed(RgnNavigationEngine* engine, const RgnAabb* changedBounds) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !changedBounds)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid changed navigation bounds");
    const Aabb converted{convert(changedBounds->min), convert(changedBounds->max)};
    if (!converted.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "changed navigation bounds are invalid");
    return protect([&]() -> RgnNavigationStatus {
        engine->value->notifyNavigationChanged(converted);
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_get_runtime_stats(
    const RgnNavigationEngine* engine, RgnNavigationEngineRuntimeStats* outputStats) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !validStructure(outputStats, engineRuntimeStatsSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Engine runtime stats output");
    const auto stats = engine->value->runtimeStats();
    outputStats->queued_jobs = stats.queuedJobs;
    outputStats->running_jobs = stats.runningJobs;
    outputStats->submitted_jobs = stats.submittedJobs;
    outputStats->completed_jobs = stats.completedJobs;
    outputStats->cancelled_jobs = stats.cancelledJobs;
    outputStats->automatic_repaths = stats.automaticRepaths;
    outputStats->local_invalidations = stats.localInvalidations;
    outputStats->cached_paths = stats.cache.entries;
    outputStats->cache_hits = stats.cache.hits;
    outputStats->cache_misses = stats.cache.misses;
    outputStats->cache_evictions = stats.cache.evictions;
    outputStats->cache_invalidations = stats.cache.invalidations;
    if (hasField(outputStats,
                 offsetof(RgnNavigationEngineRuntimeStats, cache_retained_bytes),
                 sizeof(outputStats->cache_retained_bytes)))
        outputStats->cache_retained_bytes = stats.cache.retainedBytes;
    if (hasField(outputStats,
                 offsetof(RgnNavigationEngineRuntimeStats, retained_payload_bytes),
                 sizeof(outputStats->retained_payload_bytes)))
        outputStats->retained_payload_bytes = stats.retainedPayloadBytes;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_observe_temporary_obstacle(
    RgnNavigationEngine* engine,
    const RgnNavigationTemporaryObstacleObservation* observation,
    RgnNavigationTemporaryObstacleState* outputState) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !validStructure(observation, temporaryObstacleObservationSize)
        || !outputState)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid temporary obstacle observation");
    NavigationTemporaryObstacleObservation converted;
    converted.id = observation->id;
    converted.bounds = {convert(observation->bounds.min), convert(observation->bounds.max)};
    converted.speed = observation->speed;
    converted.deltaSeconds = observation->delta_seconds;
    converted.enabled = observation->enabled != 0;
    if (!converted.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "temporary obstacle observation is invalid");
    return protect([&]() -> RgnNavigationStatus {
        *outputState = static_cast<RgnNavigationTemporaryObstacleState>(
            engine->value->observeTemporaryObstacle(converted));
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_remove_temporary_obstacle(RgnNavigationEngine* engine, uint64_t obstacleId) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || obstacleId == 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid temporary obstacle identifier");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->removeTemporaryObstacle(obstacleId)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "temporary obstacle was not found");
    });
}

} // extern "C"
