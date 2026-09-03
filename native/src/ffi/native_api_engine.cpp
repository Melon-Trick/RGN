#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_settings.h>
#include <beyond_the_stars/navigation/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/triangle_soup.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/runtime/agent_profile.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>

#include <cmath>
#include <limits>
#include <memory>
#include <vector>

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

std::optional<std::vector<Triangle>> convertTriangles(const BtsTriangle* triangles,
                                                      uint64_t triangleCount) {
    if ((triangleCount != 0 && !triangles)
        || triangleCount > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    std::vector<Triangle> converted;
    converted.reserve(static_cast<std::size_t>(triangleCount));
    for (std::size_t index = 0; index < static_cast<std::size_t>(triangleCount); ++index) {
        Triangle triangle{
            convert(triangles[index].a),
            convert(triangles[index].b),
            convert(triangles[index].c),
        };
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            return std::nullopt;
        converted.push_back(triangle);
    }
    return converted;
}

std::optional<SurfaceBuildSettings>
convertSurfaceSettings(const BtsSurfaceNavigationSettings* settings) noexcept {
    if (!validStructure(settings, surfaceSettingsSize)
        || settings->maximum_triangles > std::numeric_limits<std::size_t>::max()
        || settings->maximum_edges > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    SurfaceBuildSettings converted;
    converted.maximumProjectionDistance = settings->maximum_projection_distance;
    converted.edgeWeldTolerance = settings->edge_weld_tolerance;
    converted.maximumNormalAngleDegrees = settings->maximum_normal_angle_degrees;
    converted.normalChangeCost = settings->normal_change_cost;
    converted.maximumTriangles = static_cast<std::size_t>(settings->maximum_triangles);
    converted.maximumEdges = static_cast<std::size_t>(settings->maximum_edges);
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

std::optional<NavigationConnection> convertConnection(const BtsNavigationConnection* connection) {
    if (!validStructure(connection, navigationConnectionSize)
        || connection->guide_point_count > std::numeric_limits<std::size_t>::max()
        || (connection->guide_point_count != 0 && !connection->guide_points))
        return std::nullopt;

    NavigationTransitionMotion motion = NavigationTransitionMotion::unconstrained;
    switch (connection->motion) {
        case BTS_NAVIGATION_TRANSITION_UNCONSTRAINED:
            motion = NavigationTransitionMotion::unconstrained;
            break;
        case BTS_NAVIGATION_TRANSITION_BALLISTIC:
            motion = NavigationTransitionMotion::ballistic;
            break;
        case BTS_NAVIGATION_TRANSITION_GUIDED:
            motion = NavigationTransitionMotion::guided;
            break;
        default:
            return std::nullopt;
    }

    NavigationConnection converted;
    converted.from = regionHandle(connection->from_region);
    converted.to = regionHandle(connection->to_region);
    converted.entry = convert(connection->entry);
    converted.exit = convert(connection->exit);
    converted.action = NavAction::fromValue(connection->action);
    converted.traversalCost = connection->traversal_cost;
    converted.bidirectional = connection->bidirectional != 0;
    converted.enabled = connection->enabled != 0;
    converted.userData = connection->user_data;
    converted.constraint.motion = motion;
    converted.constraint.entryDirection = convert(connection->entry_direction);
    converted.constraint.exitDirection = convert(connection->exit_direction);
    converted.constraint.directionToleranceRadians = connection->direction_tolerance_radians;
    converted.constraint.minimumSpeed = connection->minimum_speed;
    converted.constraint.maximumSpeed = connection->maximum_speed;
    converted.constraint.duration = connection->duration;
    converted.constraint.gravity = convert(connection->gravity);
    converted.constraint.guidePoints.reserve(
        static_cast<std::size_t>(connection->guide_point_count));
    for (std::size_t index = 0; index < static_cast<std::size_t>(connection->guide_point_count);
         ++index)
        converted.constraint.guidePoints.push_back(convert(connection->guide_points[index]));
    return converted.valid() ? std::optional{std::move(converted)} : std::nullopt;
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

void copyRegion(const NavigationRegionResult& region, BtsNavigationEngineRegionInfo& output) {
    output.handle = convertHandle(region.region);
    output.domain = region.domain.value();
    output.bounds = {convert(region.bounds.min), convert(region.bounds.max)};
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
}

BtsNavigationStatus regionResult(const NavigationRegionResult& result,
                                 BtsNavigationEngineRegionInfo* output) noexcept {
    const BtsNavigationStatus status = convertEngineStatus(result.status);
    if (status != BTS_NAVIGATION_SUCCESS)
        return fail(status,
                    result.message.empty() ? "navigation region operation failed" : result.message);
    copyRegion(result, *output);
    return BTS_NAVIGATION_SUCCESS;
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
bts_navigation_engine_add_volume(BtsNavigationEngine* engine,
                                 const BtsNavigationVolume* volume,
                                 BtsNavigationEngineRegionInfo* outputRegion) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !volume || !volume->value
        || !validStructure(outputRegion, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine volume request");
    return protect(
        [&]() { return regionResult(engine->value->addVolume(volume->value), outputRegion); });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_volume(BtsNavigationEngine* engine,
                                   const BtsTriangle* triangles,
                                   uint64_t triangleCount,
                                   const BtsNavigationVolumeCreateInfo* settings,
                                   BtsNavigationEngineRegionInfo* outputRegion) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validStructure(settings, volumeCreateInfoSize)
        || !validStructure(outputRegion, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine volume build request");
    return protect([&]() -> BtsNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangleCount);
        const Aabb bounds{convert(settings->bounds.min), convert(settings->bounds.max)};
        VolumeBuildSettings buildSettings;
        buildSettings.voxelSize = settings->voxel_size;
        buildSettings.maximumVoxelCount = settings->maximum_voxels;
        buildSettings.maximumPropagatedDistanceFieldVoxelCount =
            settings->maximum_distance_field_voxels;
        buildSettings.maximumPropagatedDistance = settings->maximum_propagated_distance;
        if (!convertedTriangles || !bounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(engine->value->buildVolume(geometry, bounds, buildSettings),
                            outputRegion);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_surface(BtsNavigationEngine* engine,
                                    const BtsTriangle* triangles,
                                    uint64_t triangleCount,
                                    const BtsSurfaceNavigationSettings* settings,
                                    BtsNavigationEngineRegionInfo* outputRegion) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validStructure(outputRegion, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine surface request");
    return protect([&]() -> BtsNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangleCount);
        const auto convertedSettings = convertSurfaceSettings(settings);
        if (!convertedTriangles || !convertedSettings)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid surface geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(engine->value->buildSurface(geometry, *convertedSettings),
                            outputRegion);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground(BtsNavigationEngine* engine,
                                   const BtsTriangle* triangles,
                                   uint64_t triangleCount,
                                   const BtsAabb* bounds,
                                   const BtsGroundNavigationSettings* settings,
                                   BtsNavigationEngineRegionInfo* outputRegion) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !bounds || !validStructure(outputRegion, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground request");
    return protect([&]() -> BtsNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangleCount);
        const auto convertedSettings = convertGroundSettings(settings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedTriangles || !convertedSettings || !convertedBounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(
            engine->value->buildGround(geometry, convertedBounds, *convertedSettings),
            outputRegion);
    });
#else
    (void)engine;
    (void)triangles;
    (void)triangleCount;
    (void)bounds;
    (void)settings;
    (void)outputRegion;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_remove_region(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* region) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !region || !regionHandle(*region).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine region handle");
    return engine->value->removeRegion(regionHandle(*region))
               ? BTS_NAVIGATION_SUCCESS
               : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown or stale engine region");
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_connect_regions(
    BtsNavigationEngine* engine, const BtsNavigationConnection* connection, uint64_t* outputLink) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputLink)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output engine link is null");
    *outputLink = 0;
    if (!engine || !engine->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation engine");
    return protect([&]() -> BtsNavigationStatus {
        const auto converted = convertConnection(connection);
        if (!converted)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid navigation connection");
        const auto link = engine->value->connectRegions(*converted);
        if (!link)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "connection endpoints or engine regions were rejected");
        *outputLink = *link;
        return BTS_NAVIGATION_SUCCESS;
    });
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
