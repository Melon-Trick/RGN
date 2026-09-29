#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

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

namespace beyond_the_stars::ffi_detail {
namespace {

BtsNavigationEngineRequestState convertRequestState(NavigationEngineRequestState state) noexcept {
    switch (state) {
        case NavigationEngineRequestState::invalid:
            return BTS_NAVIGATION_ENGINE_REQUEST_INVALID;
        case NavigationEngineRequestState::queued:
            return BTS_NAVIGATION_ENGINE_REQUEST_QUEUED;
        case NavigationEngineRequestState::running:
            return BTS_NAVIGATION_ENGINE_REQUEST_RUNNING;
        case NavigationEngineRequestState::succeeded:
            return BTS_NAVIGATION_ENGINE_REQUEST_SUCCEEDED;
        case NavigationEngineRequestState::failed:
            return BTS_NAVIGATION_ENGINE_REQUEST_FAILED;
        case NavigationEngineRequestState::cancelled:
            return BTS_NAVIGATION_ENGINE_REQUEST_CANCELLED;
    }
    return BTS_NAVIGATION_ENGINE_REQUEST_INVALID;
}

void copyStart(const NavigationStartResult& result, BtsNavigationEngineStartInfo& output) noexcept {
    output.request_id = result.request;
    output.path_status = convertPathStatus(result.pathStatus);
}

} // namespace
} // namespace beyond_the_stars::ffi_detail

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_async(BtsNavigationEngine* engine,
                                     const BtsNavigationEngineHandle* agent,
                                     const BtsVec3* currentPosition,
                                     const BtsVec3* destination,
                                     BtsNavigationEngineRequest** outputRequest) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputRequest)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output Engine request is null");
    *outputRequest = nullptr;
    if (!engine || !engine->value || !agent || !currentPosition || !destination
        || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid asynchronous Engine request");
    return protect([&]() -> BtsNavigationStatus {
        // Prepare the C owner before native publication: allocation refusal must not strand
        // an accepted replacement whose observer could not be returned to the caller.
        auto output = std::make_unique<BtsNavigationEngineRequest>();
        NavigationEngineRequest request = engine->value->navigateAsync(
            agentHandle(*agent), convert(*currentPosition), convert(*destination));
        if (!request.valid())
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "asynchronous Engine request was rejected");
        output->value = std::move(request);
        *outputRequest = output.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_through(BtsNavigationEngine* engine,
                                       const BtsNavigationEngineHandle* agent,
                                       const BtsVec3* currentPosition,
                                       const BtsVec3* destinations,
                                       uint64_t destinationCount,
                                       BtsNavigationEngineStartInfo* outputStart) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !currentPosition || !destinations
        || destinationCount == 0 || destinationCount > std::numeric_limits<std::size_t>::max()
        || !agentHandle(*agent).valid() || !validStructure(outputStart, engineStartInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine waypoint request");
    return protect([&]() -> BtsNavigationStatus {
        std::vector<Vec3> converted;
        converted.reserve(static_cast<std::size_t>(destinationCount));
        for (uint64_t index = 0; index < destinationCount; ++index)
            converted.push_back(convert(destinations[index]));
        const NavigationStartResult result = engine->value->navigateThrough(
            agentHandle(*agent), convert(*currentPosition), converted);
        copyStart(result, *outputStart);
        const BtsNavigationStatus status = convertEngineStatus(result.status);
        return status == BTS_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "Engine waypoint request failed"
                                                 : result.message);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_append_destination(BtsNavigationEngine* engine,
                                         const BtsNavigationEngineHandle* agent,
                                         const BtsVec3* destination) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !destination || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid appended Engine destination");
    return protect([&]() -> BtsNavigationStatus {
        return engine->value->appendDestination(agentHandle(*agent), convert(*destination))
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "Engine destination append failed");
    });
}

void BTS_NATIVE_CALL bts_navigation_engine_request_destroy(BtsNavigationEngineRequest* request) {
    delete request;
}

uint64_t BTS_NATIVE_CALL
bts_navigation_engine_request_id(const BtsNavigationEngineRequest* request) {
    return request ? request->value.id() : 0;
}

BtsNavigationEngineRequestState BTS_NATIVE_CALL
bts_navigation_engine_request_state(const BtsNavigationEngineRequest* request) {
    return request ? beyond_the_stars::ffi_detail::convertRequestState(request->value.state())
                   : BTS_NAVIGATION_ENGINE_REQUEST_INVALID;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_request_cancel(BtsNavigationEngineRequest* request) {
    using namespace beyond_the_stars::ffi_detail;
    if (!request)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine request");
    return request->value.cancel()
               ? BTS_NAVIGATION_SUCCESS
               : fail(BTS_NAVIGATION_NOT_READY, "Engine request can no longer be cancelled");
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_request_wait(
    const BtsNavigationEngineRequest* request, uint64_t timeoutMilliseconds) {
    using namespace beyond_the_stars::ffi_detail;
    if (!request
        || timeoutMilliseconds > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine request wait");
    return protect([&]() -> BtsNavigationStatus {
        return request->value.waitFor(std::chrono::milliseconds(timeoutMilliseconds))
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_NOT_READY, "Engine request wait elapsed");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_request_get_result(
    const BtsNavigationEngineRequest* request, BtsNavigationEngineStartInfo* outputStart) {
    using namespace beyond_the_stars::ffi_detail;
    if (!request || !validStructure(outputStart, engineStartInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine request result output");
    return protect([&]() -> BtsNavigationStatus {
        // The result owns its diagnostic string. Copy before writing caller storage; a refused
        // observation must not alter either that output or the retained terminal result.
        const auto result = request->value.result();
        if (!result)
            return fail(BTS_NAVIGATION_NOT_READY, "Engine request result is not available");
        copyStart(*result, *outputStart);
        const BtsNavigationStatus status = convertEngineStatus(result->status);
        return status == BTS_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result->message.empty() ? "asynchronous Engine navigation failed"
                                                  : result->message);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_notify_changed(BtsNavigationEngine* engine, const BtsAabb* changedBounds) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !changedBounds)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid changed navigation bounds");
    const Aabb converted{convert(changedBounds->min), convert(changedBounds->max)};
    if (!converted.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "changed navigation bounds are invalid");
    return protect([&]() -> BtsNavigationStatus {
        engine->value->notifyNavigationChanged(converted);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_get_runtime_stats(
    const BtsNavigationEngine* engine, BtsNavigationEngineRuntimeStats* outputStats) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validStructure(outputStats, engineRuntimeStatsSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine runtime stats output");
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
                 offsetof(BtsNavigationEngineRuntimeStats, cache_retained_bytes),
                 sizeof(outputStats->cache_retained_bytes)))
        outputStats->cache_retained_bytes = stats.cache.retainedBytes;
    if (hasField(outputStats,
                 offsetof(BtsNavigationEngineRuntimeStats, retained_payload_bytes),
                 sizeof(outputStats->retained_payload_bytes)))
        outputStats->retained_payload_bytes = stats.retainedPayloadBytes;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_observe_temporary_obstacle(
    BtsNavigationEngine* engine,
    const BtsNavigationTemporaryObstacleObservation* observation,
    BtsNavigationTemporaryObstacleState* outputState) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validStructure(observation, temporaryObstacleObservationSize)
        || !outputState)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid temporary obstacle observation");
    NavigationTemporaryObstacleObservation converted;
    converted.id = observation->id;
    converted.bounds = {convert(observation->bounds.min), convert(observation->bounds.max)};
    converted.speed = observation->speed;
    converted.deltaSeconds = observation->delta_seconds;
    converted.enabled = observation->enabled != 0;
    if (!converted.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "temporary obstacle observation is invalid");
    return protect([&]() -> BtsNavigationStatus {
        *outputState = static_cast<BtsNavigationTemporaryObstacleState>(
            engine->value->observeTemporaryObstacle(converted));
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_remove_temporary_obstacle(BtsNavigationEngine* engine, uint64_t obstacleId) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || obstacleId == 0)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid temporary obstacle identifier");
    return protect([&]() -> BtsNavigationStatus {
        return engine->value->removeTemporaryObstacle(obstacleId)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "temporary obstacle was not found");
    });
}

} // extern "C"
