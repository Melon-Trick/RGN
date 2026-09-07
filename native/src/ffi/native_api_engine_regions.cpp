#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_navigation_provider.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>
#include <beyond_the_stars/world/volume/volume_build_settings.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#endif

#include <limits>
#include <memory>
#include <vector>

namespace beyond_the_stars::ffi_detail {
namespace {

std::optional<std::vector<Triangle>> convertTriangles(const BtsTriangle* triangles,
                                                      uint64_t triangle_count) {
    if ((triangle_count != 0 && !triangles)
        || triangle_count > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    std::vector<Triangle> converted;
    converted.reserve(static_cast<std::size_t>(triangle_count));
    for (std::size_t index = 0; index < static_cast<std::size_t>(triangle_count); ++index) {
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
                                 BtsNavigationEngineRegionInfo* output_region) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !volume || !volume->value
        || !validStructure(output_region, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine volume request");
    return protect(
        [&]() { return regionResult(engine->value->addVolume(volume->value), output_region); });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_volume(BtsNavigationEngine* engine,
                                   const BtsTriangle* triangles,
                                   uint64_t triangle_count,
                                   const BtsNavigationVolumeCreateInfo* settings,
                                   BtsNavigationEngineRegionInfo* output_region) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validStructure(settings, volumeCreateInfoSize)
        || !validStructure(output_region, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine volume build request");
    return protect([&]() -> BtsNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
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
                            output_region);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_surface(BtsNavigationEngine* engine,
                                    const BtsTriangle* triangles,
                                    uint64_t triangle_count,
                                    const BtsSurfaceNavigationSettings* settings,
                                    BtsNavigationEngineRegionInfo* output_region) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !validStructure(output_region, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine surface request");
    return protect([&]() -> BtsNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        const auto convertedSettings = convertSurfaceSettings(settings);
        if (!convertedTriangles || !convertedSettings)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid surface geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(engine->value->buildSurface(geometry, *convertedSettings),
                            output_region);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground(BtsNavigationEngine* engine,
                                   const BtsTriangle* triangles,
                                   uint64_t triangle_count,
                                   const BtsAabb* bounds,
                                   const BtsGroundNavigationSettings* settings,
                                   BtsNavigationEngineRegionInfo* output_region) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !bounds
        || !validStructure(output_region, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground request");
    return protect([&]() -> BtsNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        const auto convertedSettings = convertGroundSettings(settings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedTriangles || !convertedSettings || !convertedBounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(
            engine->value->buildGround(geometry, convertedBounds, *convertedSettings),
            output_region);
    });
#else
    (void)engine;
    (void)triangles;
    (void)triangle_count;
    (void)bounds;
    (void)settings;
    (void)output_region;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground_stream(BtsNavigationEngine* engine,
                                          const BtsTriangle* triangles,
                                          uint64_t triangle_count,
                                          const BtsAabb* bounds,
                                          const BtsGroundNavigationSettings* ground_settings,
                                          const BtsGroundStreamingSettings* streaming_settings,
                                          BtsNavigationEngineRegionInfo* output_region,
                                          BtsGroundStreamingUpdate* output_update) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !bounds || !validStructure(output_region, engineRegionInfoSize)
        || !validStructure(output_update, groundStreamingUpdateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream build request");
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedGround = convertGroundSettings(ground_settings);
        const auto convertedStreaming = convertStreamingSettings(streaming_settings);
        const auto convertedPolicy = convertRegionPolicy(streaming_settings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedGround || !convertedStreaming || !convertedPolicy || !convertedBounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "invalid Ground stream geometry or settings");
        if (const auto rejected = validateStreamTriangleCount(
                triangles, triangle_count, *convertedStreaming, *output_update))
            return *rejected;
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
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
        writeStreamingUpdate(update, *output_update);
        if (!result)
            return fail(streamingStatus(update.status),
                        update.message.empty() ? result.message : update.message);
        return regionResult(result, output_region);
    });
#else
    (void)engine;
    (void)triangles;
    (void)triangle_count;
    (void)bounds;
    (void)ground_settings;
    (void)streaming_settings;
    (void)output_region;
    (void)output_update;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_synchronize_ground_stream(
    BtsNavigationEngine* engine,
    const BtsNavigationEngineHandle* region,
    const BtsTriangle* triangles,
    uint64_t triangle_count,
    const BtsAabb* bounds,
    const BtsGroundNavigationSettings* ground_settings,
    const BtsGroundStreamingSettings* streaming_settings,
    BtsGroundStreamingUpdate* output_update) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid() || !bounds
        || !validStructure(output_update, groundStreamingUpdateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream synchronization");
    return protect([&]() -> BtsNavigationStatus {
        const auto convertedGround = convertGroundSettings(ground_settings);
        const auto convertedStreaming = convertStreamingSettings(streaming_settings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedGround || !convertedStreaming || !convertedBounds.valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "invalid Ground stream geometry or settings");
        if (const auto rejected = validateStreamTriangleCount(
                triangles, triangle_count, *convertedStreaming, *output_update))
            return *rejected;
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        if (!convertedTriangles)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangles");
        TriangleSoup geometry(std::move(*convertedTriangles));
        const GroundStreamingUpdate update =
            engine->value->synchronizeGroundStream(regionHandle(*region),
                                                   geometry,
                                                   convertedBounds,
                                                   *convertedGround,
                                                   *convertedStreaming);
        writeStreamingUpdate(update, *output_update);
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
    (void)triangle_count;
    (void)bounds;
    (void)ground_settings;
    (void)streaming_settings;
    (void)output_update;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_get_ground_stream_state(const BtsNavigationEngine* engine,
                                              const BtsNavigationEngineHandle* region,
                                              BtsGroundStreamingState* output_state) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid()
        || !validStructure(output_state, groundStreamingStateSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream state request");
    return protect([&]() -> BtsNavigationStatus {
        const auto state = engine->value->groundStreamState(regionHandle(*region));
        if (!state)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "region is stale or not a Ground stream");
        output_state->revision = state->revision;
        output_state->active_tile_count = state->activeTileCount;
        output_state->coarse_tile_count = state->coarseTileCount;
        output_state->pending_refinement_count = state->pendingRefinementCount;
        output_state->refinement_status = streamingStatus(state->refinementStatus);
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)engine;
    (void)region;
    (void)output_state;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_build_ground_lod(BtsNavigationEngine* engine,
                                       const BtsTriangle* triangles,
                                       uint64_t triangle_count,
                                       const BtsAabb* bounds,
                                       const BtsGroundLodLevelRequest* const* levels,
                                       uint64_t level_count,
                                       BtsGroundLodResultInfo* output_info) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!validStructure(output_info, sizeof(BtsGroundLodResultInfo)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD diagnostics buffer");
    output_info->stage = BTS_GROUND_LOD_VALIDATION;
    output_info->reserved = 0;
    output_info->failed_level = UINT64_MAX;
    output_info->attempted_level_count = 0;
    output_info->input_triangle_count = 0;
    if (!engine || !engine->value || !bounds || !levels || level_count == 0
        || level_count > std::numeric_limits<std::size_t>::max() / sizeof(*levels))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD request");
    for (std::size_t index = 0; index < level_count; ++index) {
        const auto* level = levels[index];
        if (!validStructure(level, sizeof(BtsGroundLodLevelRequest))
            || !validStructure(level->output_region, engineRegionInfoSize)
            || !validStructure(level->output_update, groundStreamingUpdateSize)) {
            output_info->failed_level = index;
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD level buffers");
        }
    }
    for (std::size_t index = 0; index < level_count; ++index) {
        auto* region = levels[index]->output_region;
        auto* update = levels[index]->output_update;
        BtsNavigationEngineRegionInfo clearedRegion = BTS_NAVIGATION_ENGINE_REGION_INFO_INIT;
        BtsGroundStreamingUpdate clearedUpdate = BTS_GROUND_STREAMING_UPDATE_INIT;
        clearedRegion.struct_size = region->struct_size;
        clearedUpdate.struct_size = update->struct_size;
        *region = clearedRegion;
        *update = clearedUpdate;
    }
#if defined(BEYONDTHESTARS_HAS_GROUND)
    return protect([&]() -> BtsNavigationStatus {
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedBounds.valid() || (triangle_count && !triangles)
            || triangle_count > std::numeric_limits<std::size_t>::max() / sizeof(Triangle))
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD geometry");
        std::vector<NavigationGroundLodLevel> converted;
        converted.reserve(static_cast<std::size_t>(level_count));
        std::size_t limit = std::numeric_limits<std::size_t>::max();
        for (std::size_t index = 0; index < level_count; ++index) {
            const auto ground = convertGroundSettings(levels[index]->ground);
            const auto streaming = convertStreamingSettings(levels[index]->streaming);
            const auto policy = convertRegionPolicy(levels[index]->streaming);
            if (!ground || !streaming || !policy) {
                output_info->failed_level = index;
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD level settings");
            }
            limit = std::min(limit, streaming->maximumInputTriangles);
            converted.push_back({*ground, *streaming, *policy});
        }
        output_info->stage = BTS_GROUND_LOD_CAPTURE;
        if (triangle_count > limit) {
            output_info->input_triangle_count = static_cast<uint64_t>(limit) + 1;
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED,
                        "Ground LOD input triangle budget exceeded before conversion");
        }
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        if (!convertedTriangles)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD triangles");
        TriangleSoup geometry(std::move(*convertedTriangles));
        const auto result = engine->value->buildGroundLod(geometry, convertedBounds, converted);
        output_info->stage = static_cast<BtsGroundLodStage>(result.stage);
        output_info->failed_level = result.failedLevel ? *result.failedLevel : UINT64_MAX;
        output_info->input_triangle_count = result.inputTriangleCount;
        output_info->attempted_level_count = result.updates.size();
        for (std::size_t index = 0; index < result.updates.size(); ++index)
            writeStreamingUpdate(result.updates[index], *levels[index]->output_update);
        if (!result)
            return fail(convertEngineStatus(result.status),
                        result.message.empty() ? "Ground LOD allocation budget exhausted"
                                               : std::string_view(result.message));
        for (std::size_t index = 0; index < result.regions.size(); ++index)
            copyRegion(result.regions[index], *levels[index]->output_region);
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)triangles;
    (void)triangle_count;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground LOD is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_remove_region(
    BtsNavigationEngine* engine, const BtsNavigationEngineHandle* region) {
    using namespace beyond_the_stars::ffi_detail;
    if (!engine || !engine->value || !region || !regionHandle(*region).valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid engine region handle");
    return protect([&]() -> BtsNavigationStatus {
        return engine->value->removeRegion(regionHandle(*region))
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown or stale engine region");
    });
}

} // extern "C"
