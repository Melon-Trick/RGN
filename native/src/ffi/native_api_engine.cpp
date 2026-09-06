#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <limits>
#include <memory>

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_create(
    const BtsNavigationEngineCreateInfo* createInfo, BtsNavigationEngine** outputEngine) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputEngine)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output navigation engine is null");
    *outputEngine = nullptr;
    if (!validStructure(createInfo, engineCreateInfoSize)
        || createInfo->maximum_diagnostic_records == 0
        || createInfo->maximum_diagnostic_records > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine settings");
    return protect([&]() -> BtsNavigationStatus {
        NavigationEngineSettings settings;
        settings.maximumDiagnosticRecords =
            static_cast<std::size_t>(createInfo->maximum_diagnostic_records);
        if (hasField(createInfo,
                     offsetof(BtsNavigationEngineCreateInfo, temporary_obstacle_padding),
                     sizeof(createInfo->temporary_obstacle_padding))) {
            if (createInfo->worker_count > std::numeric_limits<std::size_t>::max()
                || createInfo->maximum_queued_jobs > std::numeric_limits<std::size_t>::max()
                || createInfo->maximum_cached_paths > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "navigation engine resource setting exceeds this platform");
            settings.workerCount = static_cast<std::size_t>(createInfo->worker_count);
            settings.maximumQueuedJobs = static_cast<std::size_t>(createInfo->maximum_queued_jobs);
            settings.maximumCachedPaths =
                static_cast<std::size_t>(createInfo->maximum_cached_paths);
            settings.localRebuildPriority = createInfo->local_rebuild_priority;
            settings.nearAgentPriorityBoost = createInfo->near_agent_priority_boost;
            settings.nearAgentDistance = createInfo->near_agent_distance;
            settings.temporaryObstacles.stationarySpeedThreshold =
                createInfo->stationary_obstacle_speed;
            settings.temporaryObstacles.stationarySeconds = createInfo->stationary_obstacle_seconds;
            settings.temporaryObstacles.geometryPadding = createInfo->temporary_obstacle_padding;
        }
        if (hasField(createInfo,
                     offsetof(BtsNavigationEngineCreateInfo, maximum_cached_path_bytes),
                     sizeof(createInfo->maximum_cached_path_bytes))) {
            if (createInfo->maximum_cached_path_bytes > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "navigation engine cache byte budget exceeds this platform");
            settings.maximumCachedPathBytes =
                static_cast<std::size_t>(createInfo->maximum_cached_path_bytes);
        }
        if (hasField(createInfo,
                     offsetof(BtsNavigationEngineCreateInfo, maximum_retained_bytes),
                     sizeof(createInfo->maximum_retained_bytes))) {
            if (createInfo->maximum_retained_bytes > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "Engine retained byte budget exceeds this platform");
            settings.maximumRetainedBytes =
                static_cast<std::size_t>(createInfo->maximum_retained_bytes);
        }
        auto engine = std::make_unique<BtsNavigationEngine>();
        engine->value = std::make_unique<NavigationEngine>(settings);
        if (!engine->value->valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "navigation engine creation failed");
        *outputEngine = engine.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_engine_destroy(BtsNavigationEngine* engine) {
    delete engine;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_agent_create(BtsNavigationEngine* engine,
                                   const BtsNavigationAgentProfile* agent,
                                   const BtsMovementControllerSettings* movement,
                                   BtsNavigationEngineHandle* outputAgent) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputAgent)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine agent is null");
    *outputAgent = BTS_NAVIGATION_ENGINE_HANDLE_INVALID;
    if (!engine || !engine->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine");
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedAgent = convertAgentProfile(agent);
        const auto convertedMovement = convertMovementSettings(movement);
        if (!convertedAgent || !convertedMovement)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent settings");
        const auto handle =
            engine->value->createAgent(engineAgentSettings(*convertedAgent, *convertedMovement));
        if (!handle)
            return fail(BTS_NAVIGATION_INTERNAL_ERROR, "engine agent creation failed");
        *outputAgent = convertHandle(*handle);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_agent_destroy(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent handle");
    return engine->value->destroyAgent(agentHandle(*agent))
               ? BTS_NAVIGATION_SUCCESS
               : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown or stale engine agent");
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate(BtsNavigationEngine* engine,
                               const BtsNavigationEngineHandle* agent,
                               const BtsVec3* currentPosition,
                               const BtsVec3* destination,
                               BtsNavigationEngineStartInfo* outputStart) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !currentPosition || !destination
        || !agentHandle(*agent).valid() || !validStructure(outputStart, engineStartInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine navigation request");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = engine->value->navigate(
            agentHandle(*agent), convert(*currentPosition), convert(*destination));
        const BtsNavigationStatus status = convertEngineStatus(result.status);
        outputStart->request_id = result.request;
        outputStart->path_status = convertPathStatus(result.pathStatus);
        return status == BTS_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "engine navigation failed" : result.message);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_cancel(BtsNavigationEngine* engine, const BtsNavigationEngineHandle* agent) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent handle");
    return engine->value->cancel(agentHandle(*agent))
               ? BTS_NAVIGATION_SUCCESS
               : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown or inactive engine agent");
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_update(BtsNavigationEngine* engine,
                             const BtsNavigationEngineHandle* agent,
                             const BtsMovementState* state,
                             float deltaTime,
                             BtsNavigationEngineFrame* outputFrame) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(state, movementStateSize)
        || !validStructure(outputFrame, engineFrameSize) || !std::isfinite(deltaTime)
        || deltaTime <= 0.0F)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine update request");
    MovementState converted;
    converted.position = convert(state->position);
    converted.velocity = convert(state->velocity);
    converted.acceleration = convert(state->acceleration);
    converted.forward = convert(state->forward);
    converted.up = convert(state->up);
    if (!converted.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine movement state");
    return protect([&]() -> BtsNavigationStatus {
        const NavigationEngineFrame frame =
            engine->value->update(agentHandle(*agent), converted, deltaTime);
        if (frame.state == NavigationEngineAgentState::unknown)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        frame.message.empty() ? "unknown engine agent" : frame.message);
        copyFrame(frame, *outputFrame);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_status(const BtsNavigationEngine* engine,
                                 const BtsNavigationEngineHandle* agent,
                                 BtsNavigationEngineFrame* outputFrame) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(outputFrame, engineFrameSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine status request");
    return protect([&]() -> BtsNavigationStatus {
        const NavigationEngineFrame frame = engine->value->status(agentHandle(*agent));
        if (frame.state == NavigationEngineAgentState::unknown)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        frame.message.empty() ? "unknown engine agent" : frame.message);
        copyFrame(frame, *outputFrame);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_route(const BtsNavigationEngine* engine,
                                const BtsNavigationEngineHandle* agent,
                                BtsNavigationPath** outputPath) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputPath)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine route is null");
    *outputPath = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine route request");
    return protect([&]() -> BtsNavigationStatus {
        auto route = engine->value->route(agentHandle(*agent));
        if (!route)
            return fail(BTS_NAVIGATION_NOT_READY, "engine route is not available");
        auto path = std::make_unique<BtsNavigationPath>();
        path->value = std::move(route->path);
        *outputPath = path.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_capture_ground_debug(BtsNavigationEngine* engine,
                                           const BtsNavigationEngineHandle* region,
                                           BtsGroundDebugSnapshot** outputSnapshot) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputSnapshot)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output ground debug snapshot is null");
    *outputSnapshot = nullptr;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground debug request");
    return protect([&]() -> BtsNavigationStatus {
        auto snapshot = engine->value->captureGroundDebug(regionHandle(*region));
        if (!snapshot)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region is not a ground provider");
        auto output = std::make_unique<BtsGroundDebugSnapshot>();
        output->value = std::move(*snapshot);
        *outputSnapshot = output.release();
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)engine;
    (void)region;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_ground_info(const BtsNavigationEngine* engine,
                                      const BtsNavigationEngineHandle* region,
                                      BtsGroundNavigationInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid()
        || !validStructure(outputInfo, groundInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground info request");
    const auto field = engine->value->groundInfo(regionHandle(*region));
    if (!field)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region is stale or is not ground navigation");
    writeGroundInfo(*outputInfo, *field);
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)engine;
    (void)region;
    (void)outputInfo;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_query(BtsNavigationEngine* engine,
                                     const BtsNavigationEngineHandle* agent,
                                     const BtsNavigationPathQuery* query,
                                     BtsNavigationEngineStartInfo* outputStart) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(outputStart, engineStartInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid configured engine request");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine path query");
        NavigationRequestSettings settings;
        settings.pathfinding = *options;
        const auto result = engine->value->navigate(
            agentHandle(*agent), convert(query->start), convert(query->goal), settings);
        const BtsNavigationStatus status = convertEngineStatus(result.status);
        outputStart->request_id = result.request;
        outputStart->path_status = convertPathStatus(result.pathStatus);
        return status == BTS_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "engine navigation failed" : result.message);
    });
}

} // extern "C"
