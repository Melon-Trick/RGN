#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/motion/motion_conversion.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/ground/ground_conversion.h>
#include <rgn/ffi/world/ground/ground_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_create(
    const RgnNavigationEngineCreateInfo* create_info, RgnNavigationEngine** output_engine) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!output_engine)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output navigation engine is null");
    *output_engine = nullptr;
    if (!validStructure(create_info, engineCreateInfoSize)
        || create_info->maximum_diagnostic_records == 0
        || create_info->maximum_diagnostic_records > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine settings");
    return protect([&]() -> RgnNavigationStatus {
        NavigationEngineSettings settings;
        settings.maximumDiagnosticRecords =
            static_cast<std::size_t>(create_info->maximum_diagnostic_records);
        if (hasField(create_info,
                     offsetof(RgnNavigationEngineCreateInfo, temporary_obstacle_padding),
                     sizeof(create_info->temporary_obstacle_padding))) {
            if (create_info->worker_count > std::numeric_limits<std::size_t>::max()
                || create_info->maximum_queued_jobs > std::numeric_limits<std::size_t>::max()
                || create_info->maximum_cached_paths > std::numeric_limits<std::size_t>::max())
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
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
                     offsetof(RgnNavigationEngineCreateInfo, maximum_cached_path_bytes),
                     sizeof(create_info->maximum_cached_path_bytes))) {
            if (create_info->maximum_cached_path_bytes > std::numeric_limits<std::size_t>::max())
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                            "navigation engine cache byte budget exceeds this platform");
            settings.maximumCachedPathBytes =
                static_cast<std::size_t>(create_info->maximum_cached_path_bytes);
        }
        if (hasField(create_info,
                     offsetof(RgnNavigationEngineCreateInfo, maximum_retained_bytes),
                     sizeof(create_info->maximum_retained_bytes))) {
            if (create_info->maximum_retained_bytes > std::numeric_limits<std::size_t>::max())
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                            "Engine retained byte budget exceeds this platform");
            settings.maximumRetainedBytes =
                static_cast<std::size_t>(create_info->maximum_retained_bytes);
        }
        auto engine = std::make_unique<RgnNavigationEngine>();
        engine->value = std::make_unique<NavigationEngine>(settings);
        if (!engine->value->valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "navigation engine creation failed");
        *output_engine = engine.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_engine_destroy(RgnNavigationEngine* engine) {
    delete engine;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_agent_create(RgnNavigationEngine* engine,
                                   const RgnNavigationAgentProfile* agent,
                                   const RgnMovementControllerSettings* movement,
                                   RgnNavigationEngineHandle* output_agent) {
    return rgn_navigation_engine_agent_create_configured(
        engine, agent, movement, nullptr, output_agent);
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_agent_create_configured(RgnNavigationEngine* engine,
                                              const RgnNavigationAgentProfile* agent,
                                              const RgnMovementControllerSettings* movement,
                                              const RgnNavigationObservationSettings* observation,
                                              RgnNavigationEngineHandle* output_agent) {
    using namespace rgn::ffi_detail;
    if (!output_agent)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output engine agent is null");
    *output_agent = RGN_NAVIGATION_ENGINE_HANDLE_INVALID;
    if (!engine || !engine->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine");
    return protect([&]() -> RgnNavigationStatus {
        const auto convertedAgent = convertAgentProfile(agent);
        const auto convertedMovement = convertMovementSettings(movement);
        if (!convertedAgent || !convertedMovement)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent settings");
        auto settings = engineAgentSettings(*convertedAgent, *convertedMovement);
        if (observation) {
            if (!validStructure(observation, sizeof(RgnNavigationObservationSettings))
                || observation->no_locomotion > 1 || observation->replan_on_deviation > 1)
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid observation settings");
            settings.observation = {observation->no_locomotion != 0,
                                    observation->replan_on_deviation != 0,
                                    observation->maximum_deviation,
                                    observation->replan_interval_seconds};
            if (!settings.observation.valid())
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid observation limits");
        }
        const auto handle = engine->value->createAgent(settings);
        if (!handle)
            return fail(RGN_NAVIGATION_INTERNAL_ERROR, "engine agent creation failed");
        *output_agent = convertHandle(*handle);
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_agent_destroy(
    RgnNavigationEngine* engine, const RgnNavigationEngineHandle* agent) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent handle");
    return engine->value->destroyAgent(agentHandle(*agent))
               ? RGN_NAVIGATION_SUCCESS
               : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "unknown or stale engine agent");
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate(RgnNavigationEngine* engine,
                               const RgnNavigationEngineHandle* agent,
                               const RgnVec3* current_position,
                               const RgnVec3* destination,
                               RgnNavigationEngineStartInfo* output_start) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !current_position || !destination
        || !agentHandle(*agent).valid() || !validStructure(output_start, engineStartInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine navigation request");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = engine->value->navigate(
            agentHandle(*agent), convert(*current_position), convert(*destination));
        const RgnNavigationStatus status = convertEngineStatus(result.status);
        output_start->request_id = result.request;
        output_start->path_status = convertPathStatus(result.pathStatus);
        return status == RGN_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "engine navigation failed" : result.message);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_cancel(RgnNavigationEngine* engine, const RgnNavigationEngineHandle* agent) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine agent handle");
    return engine->value->cancel(agentHandle(*agent))
               ? RGN_NAVIGATION_SUCCESS
               : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "unknown or inactive engine agent");
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_update(RgnNavigationEngine* engine,
                             const RgnNavigationEngineHandle* agent,
                             const RgnMovementState* state,
                             float delta_time,
                             RgnNavigationEngineFrame* output_frame) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(state, movementStateSize)
        || !validStructure(output_frame, engineFrameSize) || !std::isfinite(delta_time)
        || delta_time <= 0.0F)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine update request");
    const MovementState converted = convertMovementState(*state);
    if (!converted.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine movement state");
    return protect([&]() -> RgnNavigationStatus {
        const NavigationEngineFrame frame =
            engine->value->update(agentHandle(*agent), converted, delta_time);
        if (frame.state == NavigationEngineAgentState::unknown)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        frame.message.empty() ? "unknown engine agent" : frame.message);
        copyFrame(frame, *output_frame);
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_status(const RgnNavigationEngine* engine,
                                 const RgnNavigationEngineHandle* agent,
                                 RgnNavigationEngineFrame* output_frame) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(output_frame, engineFrameSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine status request");
    return protect([&]() -> RgnNavigationStatus {
        const NavigationEngineFrame frame = engine->value->status(agentHandle(*agent));
        if (frame.state == NavigationEngineAgentState::unknown)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        frame.message.empty() ? "unknown engine agent" : frame.message);
        copyFrame(frame, *output_frame);
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_route(const RgnNavigationEngine* engine,
                                const RgnNavigationEngineHandle* agent,
                                RgnNavigationPath** output_path) {
    using namespace rgn::ffi_detail;
    if (!output_path)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output engine route is null");
    *output_path = nullptr;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine route request");
    return protect([&]() -> RgnNavigationStatus {
        auto route = engine->value->route(agentHandle(*agent));
        if (!route)
            return fail(RGN_NAVIGATION_NOT_READY, "engine route is not available");
        auto path = std::make_unique<RgnNavigationPath>();
        path->value = std::move(route->path);
        *output_path = path.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_capture_ground_debug(RgnNavigationEngine* engine,
                                           const RgnNavigationEngineHandle* region,
                                           RgnGroundDebugSnapshot** output_snapshot) {
    using namespace rgn::ffi_detail;
    if (!output_snapshot)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output ground debug snapshot is null");
    *output_snapshot = nullptr;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground debug request");
    return protect([&]() -> RgnNavigationStatus {
        auto snapshot = engine->value->captureGroundDebug(regionHandle(*region));
        if (!snapshot)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "region is not a ground provider");
        auto output = std::make_unique<RgnGroundDebugSnapshot>();
        output->value = std::move(*snapshot);
        *output_snapshot = output.release();
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    (void)engine;
    (void)region;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_ground_info(const RgnNavigationEngine* engine,
                                      const RgnNavigationEngineHandle* region,
                                      RgnGroundNavigationInfo* output_info) {
    using namespace rgn::ffi_detail;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid()
        || !validStructure(output_info, groundInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground info request");
    const auto field = engine->value->groundInfo(regionHandle(*region));
    if (!field)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "region is stale or is not ground navigation");
    writeGroundInfo(*output_info, *field);
    return RGN_NAVIGATION_SUCCESS;
#else
    (void)engine;
    (void)region;
    (void)output_info;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_navigate_query(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* agent,
                                     const RgnNavigationPathQuery* query,
                                     RgnNavigationEngineStartInfo* output_start) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid()
        || !validStructure(output_start, engineStartInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid configured engine request");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine path query");
        NavigationRequestSettings settings;
        settings.pathfinding = *options;
        const auto result = engine->value->navigate(
            agentHandle(*agent), convert(query->start), convert(query->goal), settings);
        const RgnNavigationStatus status = convertEngineStatus(result.status);
        output_start->request_id = result.request;
        output_start->path_status = convertPathStatus(result.pathStatus);
        return status == RGN_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          result.message.empty() ? "engine navigation failed" : result.message);
    });
}

} // extern "C"

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_update_action(RgnNavigationEngine* engine,
                                    const RgnNavigationEngineHandle* agent,
                                    uint64_t execution,
                                    uint64_t request,
                                    const RgnMovementState* observed,
                                    const RgnMovementState* proposed,
                                    float delta_time,
                                    RgnNavigationEngineFrame* output) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !agent || !agentHandle(*agent).valid() || !execution
        || !request || !validStructure(observed, movementStateSize)
        || !validStructure(proposed, movementStateSize) || !validStructure(output, engineFrameSize)
        || !std::isfinite(delta_time) || delta_time <= 0 || !convertMovementState(*observed).valid()
        || !convertMovementState(*proposed).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid external action proposal");
    return protect([&] {
        const auto frame = engine->value->updateAction(agentHandle(*agent),
                                                       execution,
                                                       request,
                                                       convertMovementState(*observed),
                                                       convertMovementState(*proposed),
                                                       delta_time);
        copyFrame(frame, *output);
        return RGN_NAVIGATION_SUCCESS;
    });
}
