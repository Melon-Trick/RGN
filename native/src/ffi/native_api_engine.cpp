#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/following/navigation_progress_monitor.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>

#include <cmath>
#include <limits>
#include <memory>

namespace beyond_the_stars::ffi_detail {
namespace {

NavigationEngineAgentHandle agentHandle(BtsNavigationEngineHandle handle) noexcept {
    return {handle.index, handle.generation};
}

NavigationRegionHandle regionHandle(BtsNavigationEngineHandle handle) noexcept {
    return {handle.index, handle.generation};
}

template <typename Handle>
BtsNavigationEngineHandle convertHandle(Handle handle) noexcept {
    return {handle.index(), handle.generation()};
}

BtsNavigationStatus convertEngineStatus(NavigationEngineStatus status) noexcept {
    switch (status) {
        case NavigationEngineStatus::success:
            return BTS_NAVIGATION_SUCCESS;
        case NavigationEngineStatus::invalidInput:
        case NavigationEngineStatus::notFound:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case NavigationEngineStatus::buildFailed:
            return BTS_NAVIGATION_BUILD_FAILED;
        case NavigationEngineStatus::registrationFailed:
            return BTS_NAVIGATION_INTERNAL_ERROR;
        case NavigationEngineStatus::noRoute:
            return BTS_NAVIGATION_NO_PATH;
        case NavigationEngineStatus::cancelled:
            return BTS_NAVIGATION_CANCELLED;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

BtsNavigationStatus convertPathStatus(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::success:
        case PathStatus::partial:
            return BTS_NAVIGATION_SUCCESS;
        case PathStatus::noPath:
        case PathStatus::staleVolume:
            return BTS_NAVIGATION_NO_PATH;
        case PathStatus::invalidRequest:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case PathStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        case PathStatus::cancelled:
            return BTS_NAVIGATION_CANCELLED;
        case PathStatus::timedOut:
            return BTS_NAVIGATION_TIMED_OUT;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

BtsNavigationEngineAgentState convertAgentState(NavigationEngineAgentState state) noexcept {
    switch (state) {
        case NavigationEngineAgentState::unknown:
            return BTS_NAVIGATION_ENGINE_AGENT_UNKNOWN;
        case NavigationEngineAgentState::idle:
            return BTS_NAVIGATION_ENGINE_AGENT_IDLE;
        case NavigationEngineAgentState::moving:
            return BTS_NAVIGATION_ENGINE_AGENT_MOVING;
        case NavigationEngineAgentState::traversing:
            return BTS_NAVIGATION_ENGINE_AGENT_TRAVERSING;
        case NavigationEngineAgentState::succeeded:
            return BTS_NAVIGATION_ENGINE_AGENT_SUCCEEDED;
        case NavigationEngineAgentState::failed:
            return BTS_NAVIGATION_ENGINE_AGENT_FAILED;
        case NavigationEngineAgentState::cancelled:
            return BTS_NAVIGATION_ENGINE_AGENT_CANCELLED;
    }
    return BTS_NAVIGATION_ENGINE_AGENT_UNKNOWN;
}

NavigationAgentSettings engineAgentSettings(const NavigationAgentProfile& profile,
                                            MovementControllerSettings movement) {
    NavigationAgentSettings settings;
    settings.body.radius = profile.radius;
    settings.body.height = profile.height;
    settings.motion.maximumSpeed = profile.maximumSpeed;
    settings.motion.maximumAcceleration = profile.maximumAcceleration;
    settings.motion.maximumDeceleration = profile.maximumDeceleration;
    settings.motion.maximumJerk = profile.maximumJerk;
    settings.motion.maximumTurnRateRadians = profile.maximumTurnRateRadians;
    settings.motion.moveOnlyInFacingDirection = profile.moveOnlyInFacingDirection;
    settings.domains = profile.domains;
    settings.actions = profile.actions;
    settings.tracking = movement;
    return settings;
}

void copyMovement(const MovementCommand& command, BtsMovementCommand& output) {
    output.desired_direction = convert(command.desiredDirection);
    output.desired_velocity = convert(command.desiredVelocity);
    output.desired_acceleration = convert(command.desiredAcceleration);
    output.desired_jerk = convert(command.desiredJerk);
    output.desired_forward = convert(command.desiredForward);
    output.desired_up = convert(command.desiredUp);
    output.target = convert(command.target);
    output.desired_speed = command.desiredSpeed;
    output.remaining_distance = command.remainingDistance;
    output.path_point_index = static_cast<uint64_t>(command.pathPointIndex);
    output.reached_path_end = command.reachedPathEnd ? 1U : 0U;
    output.valid = command.valid ? 1U : 0U;
}

void copyFrame(const NavigationEngineFrame& frame, BtsNavigationEngineFrame& output) {
    output.agent = convertHandle(frame.agent);
    output.request_id = frame.request;
    output.state = convertAgentState(frame.state);
    output.path_status = convertPathStatus(frame.pathStatus);
    copyMovement(frame.movement, output.movement);
    output.destination = convert(frame.destination);
    output.segment_index = static_cast<uint64_t>(frame.segmentIndex);
    output.segment_count = static_cast<uint64_t>(frame.segmentCount);
    output.has_transition = frame.traversal ? 1U : 0U;
    if (hasField(&output, offsetof(BtsNavigationEngineFrame, progress), sizeof(output.progress))) {
        output.progress.struct_size = sizeof(BtsMovementProgress);
        output.progress.struct_version = BTS_NATIVE_STRUCT_VERSION_1;
        output.progress.path_point_index = static_cast<uint64_t>(frame.progress.pathPointIndex);
        output.progress.seconds_without_progress = frame.progress.secondsWithoutProgress;
        output.progress.reference_remaining_distance = frame.progress.referenceRemainingDistance;
        output.progress.status = frame.progress.status == NavigationProgressStatus::stalled
                                     ? BTS_NAVIGATION_STALLED
                                     : BTS_NAVIGATION_PROGRESSING;
    }
}

} // namespace
} // namespace beyond_the_stars::ffi_detail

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
