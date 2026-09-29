#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/ground/ground_conversion.h>
#include <beyond_the_stars/ffi/world/ground/ground_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_create(
    const BtsNavigationEngineCreateInfo* create_info, BtsNavigationEngine** output_engine) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output_engine)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output navigation engine is null");
    *output_engine = nullptr;
    if (!validStructure(create_info, engineCreateInfoSize)
        || create_info->maximum_diagnostic_records == 0
        || create_info->maximum_diagnostic_records > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine settings");
    return protect([&]() -> BtsNavigationStatus {
        NavigationEngineSettings settings;
        settings.maximumDiagnosticRecords =
            static_cast<std::size_t>(create_info->maximum_diagnostic_records);
        if (hasField(create_info,
                     offsetof(BtsNavigationEngineCreateInfo, temporary_obstacle_padding),
                     sizeof(create_info->temporary_obstacle_padding))) {
            if (create_info->worker_count > std::numeric_limits<std::size_t>::max()
                || create_info->maximum_queued_jobs > std::numeric_limits<std::size_t>::max()
                || create_info->maximum_cached_paths > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "navigation engine resource setting exceeds this platform");
            settings.workerCount = static_cast<std::size_t>(create_info->worker_count);
            settings.maximumQueuedJobs = static_cast<std::size_t>(create_info->maximum_queued_jobs);
            settings.maximumCachedPaths =
                static_cast<std::size_t>(create_info->maximum_cached_paths);
            settings.localRebuildPriority = create_info->local_rebuild_priority;
            settings.nearAgentPriorityBoost = create_info->near_agent_priority_boost;
            settings.nearAgentDistance = create_info->near_agent_distance;
            settings.temporaryObstacles.stationarySpeedThreshold =
                create_info->stationary_obstacle_speed;
            settings.temporaryObstacles.stationarySeconds =
                create_info->stationary_obstacle_seconds;
            settings.temporaryObstacles.geometryPadding = create_info->temporary_obstacle_padding;
        }
        if (hasField(create_info,
                     offsetof(BtsNavigationEngineCreateInfo, maximum_cached_path_bytes),
                     sizeof(create_info->maximum_cached_path_bytes))) {
            if (create_info->maximum_cached_path_bytes > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "navigation engine cache byte budget exceeds this platform");
            settings.maximumCachedPathBytes =
                static_cast<std::size_t>(create_info->maximum_cached_path_bytes);
        }
        if (hasField(create_info,
                     offsetof(BtsNavigationEngineCreateInfo, maximum_retained_bytes),
                     sizeof(create_info->maximum_retained_bytes))) {
            if (create_info->maximum_retained_bytes > std::numeric_limits<std::size_t>::max())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                            "Engine retained byte budget exceeds this platform");
            settings.maximumRetainedBytes =
                static_cast<std::size_t>(create_info->maximum_retained_bytes);
        }
        auto engine = std::make_unique<BtsNavigationEngine>();
        engine->value = std::make_unique<NavigationEngine>(settings);
        if (!engine->value->valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "navigation engine creation failed");
        *output_engine = engine.release();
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
                                   BtsNavigationEngineHandle* output_agent) {
    return bts_navigation_engine_agent_create_configured(
        engine, agent, movement, nullptr, output_agent);
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_agent_create_configured(BtsNavigationEngine* engine,
                                              const BtsNavigationAgentProfile* agent,
                                              const BtsMovementControllerSettings* movement,
                                              const BtsNavigationObservationSettings* observation,
                                              BtsNavigationEngineHandle* output_agent) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output_agent)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine agent is null");
    *output_agent = BTS_NAVIGATION_ENGINE_HANDLE_INVALID;
    if (!engine || !engine->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine");
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedAgent = convertAgentProfile(agent);
        const auto convertedMovement = convertMovementSettings(movement);
        if (!convertedAgent || !convertedMovement)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent settings");
        auto settings = engineAgentSettings(*convertedAgent, *convertedMovement);
        if (observation) {
            if (!validStructure(observation, sizeof(BtsNavigationObservationSettings))
                || observation->no_locomotion > 1 || observation->replan_on_deviation > 1)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid observation settings");
            settings.observation = {observation->no_locomotion != 0,
                                    observation->replan_on_deviation != 0,
                                    observation->maximum_deviation,
                                    observation->replan_interval_seconds};
            if (!settings.observation.valid())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid observation limits");
        }
        const auto handle = engine->value->createAgent(settings);
        if (!handle)
            return fail(BTS_NAVIGATION_INTERNAL_ERROR, "engine agent creation failed");
        *output_agent = convertHandle(*handle);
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
                               const BtsVec3* current_position,
                               const BtsVec3* destination,
                               BtsNavigationEngineStartInfo* output_start) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !current_position || !destination
        || !agentHandle(*agent).valid() || !validStructure(output_start, engineStartInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine navigation request");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = engine->value->navigate(
            agentHandle(*agent), convert(*current_position), convert(*destination));
        const BtsNavigationStatus status = convertEngineStatus(result.status);
        output_start->request_id = result.request;
        output_start->path_status = convertPathStatus(result.pathStatus);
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
                             float delta_time,
                             BtsNavigationEngineFrame* output_frame) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(state, movementStateSize)
        || !validStructure(output_frame, engineFrameSize) || !std::isfinite(delta_time)
        || delta_time <= 0.0F)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine update request");
    const MovementState converted = convertMovementState(*state);
    if (!converted.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine movement state");
    return protect([&]() -> BtsNavigationStatus {
        const NavigationEngineFrame frame =
            engine->value->update(agentHandle(*agent), converted, delta_time);
        if (frame.state == NavigationEngineAgentState::unknown)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        frame.message.empty() ? "unknown engine agent" : frame.message);
        copyFrame(frame, *output_frame);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_status(const BtsNavigationEngine* engine,
                                 const BtsNavigationEngineHandle* agent,
                                 BtsNavigationEngineFrame* output_frame) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(output_frame, engineFrameSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine status request");
    return protect([&]() -> BtsNavigationStatus {
        const NavigationEngineFrame frame = engine->value->status(agentHandle(*agent));
        if (frame.state == NavigationEngineAgentState::unknown)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        frame.message.empty() ? "unknown engine agent" : frame.message);
        copyFrame(frame, *output_frame);
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_route(const BtsNavigationEngine* engine,
                                const BtsNavigationEngineHandle* agent,
                                BtsNavigationPath** output_path) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output_path)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine route is null");
    *output_path = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine route request");
    return protect([&]() -> BtsNavigationStatus {
        auto route = engine->value->route(agentHandle(*agent));
        if (!route)
            return fail(BTS_NAVIGATION_NOT_READY, "engine route is not available");
        auto path = std::make_unique<BtsNavigationPath>();
        path->value = std::move(route->path);
        *output_path = path.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_capture_ground_debug(BtsNavigationEngine* engine,
                                           const BtsNavigationEngineHandle* region,
                                           BtsGroundDebugSnapshot** output_snapshot) {
    using namespace beyond_the_stars::ffi_detail;
    if (!output_snapshot)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output ground debug snapshot is null");
    *output_snapshot = nullptr;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground debug request");
    return protect([&]() -> BtsNavigationStatus {
        auto snapshot = engine->value->captureGroundDebug(regionHandle(*region));
        if (!snapshot)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region is not a ground provider");
        auto output = std::make_unique<BtsGroundDebugSnapshot>();
        output->value = std::move(*snapshot);
        *output_snapshot = output.release();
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
                                      BtsGroundNavigationInfo* output_info) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid()
        || !validStructure(output_info, groundInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground info request");
    const auto field = engine->value->groundInfo(regionHandle(*region));
    if (!field)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region is stale or is not ground navigation");
    writeGroundInfo(*output_info, *field);
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)engine;
    (void)region;
    (void)output_info;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_navigate_query(BtsNavigationEngine* engine,
                                     const BtsNavigationEngineHandle* agent,
                                     const BtsNavigationPathQuery* query,
                                     BtsNavigationEngineStartInfo* output_start) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(output_start, engineStartInfoSize))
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
        output_start->request_id = result.request;
        output_start->path_status = convertPathStatus(result.pathStatus);
        return status == BTS_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "engine navigation failed" : result.message);
    });
}

} // extern "C"

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_update_action(BtsNavigationEngine* engine,
                                    const BtsNavigationEngineHandle* agent,
                                    uint64_t execution,
                                    uint64_t request,
                                    const BtsMovementState* observed,
                                    const BtsMovementState* proposed,
                                    float delta_time,
                                    BtsNavigationEngineFrame* output) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid() || !execution
        || !request || !validStructure(observed, movementStateSize)
        || !validStructure(proposed, movementStateSize) || !validStructure(output, engineFrameSize)
        || !std::isfinite(delta_time) || delta_time <= 0 || !convertMovementState(*observed).valid()
        || !convertMovementState(*proposed).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid external action proposal");
    return protect([&] {
        const auto frame = engine->value->updateAction(agentHandle(*agent),
                                                       execution,
                                                       request,
                                                       convertMovementState(*observed),
                                                       convertMovementState(*proposed),
                                                       delta_time);
        copyFrame(frame, *output);
        return BTS_NAVIGATION_SUCCESS;
    });
}
