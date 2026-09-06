#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/navigation/volume/volume_build_settings.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#endif

#include <limits>
#include <memory>
#include <vector>

namespace beyond_the_stars::ffi_detail {
namespace {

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

#if defined(BEYONDTHESTARS_HAS_GROUND)
std::optional<GroundStreamingSettings>
convertStreamingSettings(const BtsGroundStreamingSettings* settings) noexcept {
    if (!validStructure(settings, groundStreamingSettingsSize)
        || settings->maximum_tiles > std::numeric_limits<std::size_t>::max()
        || settings->maximum_input_triangles > std::numeric_limits<std::size_t>::max()
        || settings->maximum_triangle_references > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    GroundStreamingSettings converted;
    converted.tileSize = settings->tile_size;
    converted.tileBorder = settings->tile_border;
    converted.coarseCellScale = settings->coarse_cell_scale;
    converted.maximumTiles = static_cast<std::size_t>(settings->maximum_tiles);
    converted.maximumInputTriangles = static_cast<std::size_t>(settings->maximum_input_triangles);
    converted.maximumTriangleReferences =
        static_cast<std::size_t>(settings->maximum_triangle_references);
    converted.asynchronousRefinement = settings->asynchronous_refinement != 0;
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

std::optional<NavigationRegionPolicy>
convertRegionPolicy(const BtsGroundStreamingSettings* settings) noexcept {
    NavigationRegionPolicy converted;
    if (!settings)
        return std::nullopt;
    if (hasField(settings,
                 offsetof(BtsGroundStreamingSettings, maximum_cached_paths),
                 sizeof(settings->maximum_cached_paths))) {
        if (settings->maximum_cached_paths > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.minimumAgentRadius = settings->minimum_agent_radius;
        converted.maximumAgentRadius = settings->maximum_agent_radius;
        converted.traversalCostScale = settings->traversal_cost_scale;
        converted.detailLevel = settings->detail_level;
        converted.maximumCachedPaths = static_cast<std::size_t>(settings->maximum_cached_paths);
    }
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

void writeStreamingUpdate(const GroundStreamingUpdate& update,
                          BtsGroundStreamingUpdate& output) noexcept {
    output.revision = update.revision;
    output.input_triangle_count = update.inputTriangleCount;
    output.active_tile_count = update.activeTileCount;
    output.unchanged_tile_count = update.unchangedTileCount;
    output.rebuilt_tile_count = update.rebuiltTileCount;
    output.removed_tile_count = update.removedTileCount;
    output.pending_refinement_count = update.pendingRefinementCount;
    output.partition_nanoseconds = update.partitionNanoseconds;
    output.coarse_build_nanoseconds = update.coarseBuildNanoseconds;
    output.publication_nanoseconds = update.publicationNanoseconds;
    output.total_nanoseconds = update.totalNanoseconds;
}

BtsNavigationStatus streamingStatus(GroundStreamingStatus status) noexcept {
    switch (status) {
        case GroundStreamingStatus::success:
            return BTS_NAVIGATION_SUCCESS;
        case GroundStreamingStatus::invalidInput:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case GroundStreamingStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        case GroundStreamingStatus::buildFailed:
            return BTS_NAVIGATION_BUILD_FAILED;
        case GroundStreamingStatus::publicationFailed:
            return BTS_NAVIGATION_INTERNAL_ERROR;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

std::optional<BtsNavigationStatus>
validateStreamTriangleCount(const BtsTriangle* triangles,
                            uint64_t count,
                            const GroundStreamingSettings& settings,
                            BtsGroundStreamingUpdate& output) {
    if ((count != 0 && !triangles) || count > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangle buffer");
    if (count <= settings.maximumInputTriangles)
        return std::nullopt;
    GroundStreamingUpdate rejected;
    rejected.status = GroundStreamingStatus::budgetExceeded;
    rejected.inputTriangleCount = settings.maximumInputTriangles + 1;
    writeStreamingUpdate(rejected, output);
    return fail(BTS_NAVIGATION_BUDGET_EXCEEDED,
                "Ground streaming input triangle budget exceeded before conversion");
}

#endif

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

void copyRegion(const NavigationRegionResult& region, BtsNavigationEngineRegionInfo& output) {
    output.handle = convertHandle(region.region);
    output.domain = region.domain.value();
    output.bounds = {convert(region.bounds.min), convert(region.bounds.max)};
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

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground_stream(BtsNavigationEngine* engine,
                                          const BtsTriangle* triangles,
                                          uint64_t triangleCount,
                                          const BtsAabb* bounds,
                                          const BtsGroundNavigationSettings* groundSettings,
                                          const BtsGroundStreamingSettings* streamingSettings,
                                          BtsNavigationEngineRegionInfo* outputRegion,
                                          BtsGroundStreamingUpdate* outputUpdate) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !bounds || !validStructure(outputRegion, engineRegionInfoSize)
        || !validStructure(outputUpdate, groundStreamingUpdateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream build request");
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedGround = convertGroundSettings(groundSettings);
        const auto convertedStreaming = convertStreamingSettings(streamingSettings);
        const auto convertedPolicy = convertRegionPolicy(streamingSettings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedGround || !convertedStreaming || !convertedPolicy || !convertedBounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "invalid Ground stream geometry or settings");
        if (const auto rejected = validateStreamTriangleCount(
                triangles, triangleCount, *convertedStreaming, *outputUpdate))
            return *rejected;
        auto convertedTriangles = convertTriangles(triangles, triangleCount);
        if (!convertedTriangles)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangles");
        TriangleSoup geometry(std::move(*convertedTriangles));
        GroundStreamingUpdate update;
        const NavigationRegionResult result = engine->value->buildGroundStream(geometry,
                                                                               convertedBounds,
                                                                               *convertedGround,
                                                                               *convertedStreaming,
                                                                               *convertedPolicy,
                                                                               &update);
        writeStreamingUpdate(update, *outputUpdate);
        if (!result)
            return fail(streamingStatus(update.status),
                        update.message.empty() ? result.message : update.message);
        return regionResult(result, outputRegion);
    });
#else
    (void)engine;
    (void)triangles;
    (void)triangleCount;
    (void)bounds;
    (void)groundSettings;
    (void)streamingSettings;
    (void)outputRegion;
    (void)outputUpdate;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_synchronize_ground_stream(BtsNavigationEngine* engine,
                                                const BtsNavigationEngineHandle* region,
                                                const BtsTriangle* triangles,
                                                uint64_t triangleCount,
                                                const BtsAabb* bounds,
                                                const BtsGroundNavigationSettings* groundSettings,
                                                const BtsGroundStreamingSettings* streamingSettings,
                                                BtsGroundStreamingUpdate* outputUpdate) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid() || !bounds
        || !validStructure(outputUpdate, groundStreamingUpdateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream synchronization");
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedGround = convertGroundSettings(groundSettings);
        const auto convertedStreaming = convertStreamingSettings(streamingSettings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedGround || !convertedStreaming || !convertedBounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "invalid Ground stream geometry or settings");
        if (const auto rejected = validateStreamTriangleCount(
                triangles, triangleCount, *convertedStreaming, *outputUpdate))
            return *rejected;
        auto convertedTriangles = convertTriangles(triangles, triangleCount);
        if (!convertedTriangles)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangles");
        TriangleSoup geometry(std::move(*convertedTriangles));
        const GroundStreamingUpdate update =
            engine->value->synchronizeGroundStream(regionHandle(*region),
                                                   geometry,
                                                   convertedBounds,
                                                   *convertedGround,
                                                   *convertedStreaming);
        writeStreamingUpdate(update, *outputUpdate);
        const BtsNavigationStatus status = streamingStatus(update.status);
        return status == BTS_NAVIGATION_SUCCESS
                   ? status
                   : fail(status,
                          update.message.empty() ? "Ground stream synchronization failed"
                                                 : update.message);
    });
#else
    (void)engine;
    (void)region;
    (void)triangles;
    (void)triangleCount;
    (void)bounds;
    (void)groundSettings;
    (void)streamingSettings;
    (void)outputUpdate;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_ground_stream_state(const BtsNavigationEngine* engine,
                                              const BtsNavigationEngineHandle* region,
                                              BtsGroundStreamingState* outputState) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid()
        || !validStructure(outputState, groundStreamingStateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream state request");
    return protect([&]() -> BtsNavigationStatus {
        const auto state = engine->value->groundStreamState(regionHandle(*region));
        if (!state)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region is stale or not a Ground stream");
        outputState->revision = state->revision;
        outputState->active_tile_count = state->activeTileCount;
        outputState->coarse_tile_count = state->coarseTileCount;
        outputState->pending_refinement_count = state->pendingRefinementCount;
        outputState->refinement_status = streamingStatus(state->refinementStatus);
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)engine;
    (void)region;
    (void)outputState;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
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

} // extern "C"
