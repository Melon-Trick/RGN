#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/ground/ground_conversion.h>
#include <rgn/ffi/world/native_geometry.h>
#include <rgn/ffi/world/native_volume_settings.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/triangle_soup.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

#if defined(RGN_HAS_GROUND)
    #include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#endif

#include <vector>

namespace rgn::ffi_detail {
namespace {

#if defined(RGN_HAS_GROUND)
std::optional<GroundStreamingSettings>
convertStreamingSettings(const RgnGroundStreamingSettings* settings) noexcept {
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
convertRegionPolicy(const RgnGroundStreamingSettings* settings) noexcept {
    NavigationRegionPolicy converted;
    if (!settings)
        return std::nullopt;
    if (hasField(settings,
                 offsetof(RgnGroundStreamingSettings, maximum_cached_paths),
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
                          RgnGroundStreamingUpdate& output) noexcept {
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

RgnNavigationStatus streamingStatus(GroundStreamingStatus status) noexcept {
    switch (status) {
        case GroundStreamingStatus::success:
            return RGN_NAVIGATION_SUCCESS;
        case GroundStreamingStatus::invalidInput:
            return RGN_NAVIGATION_INVALID_ARGUMENT;
        case GroundStreamingStatus::budgetExceeded:
            return RGN_NAVIGATION_BUDGET_EXCEEDED;
        case GroundStreamingStatus::buildFailed:
            return RGN_NAVIGATION_BUILD_FAILED;
        case GroundStreamingStatus::publicationFailed:
            return RGN_NAVIGATION_INTERNAL_ERROR;
    }
    return RGN_NAVIGATION_INTERNAL_ERROR;
}

std::optional<RgnNavigationStatus>
validateStreamTriangleCount(const RgnTriangle* triangles,
                            uint64_t count,
                            const GroundStreamingSettings& settings,
                            RgnGroundStreamingUpdate& output) {
    if ((count != 0 && !triangles) || count > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangle buffer");
    if (count <= settings.maximumInputTriangles)
        return std::nullopt;
    GroundStreamingUpdate rejected;
    rejected.status = GroundStreamingStatus::budgetExceeded;
    rejected.inputTriangleCount = settings.maximumInputTriangles + 1;
    writeStreamingUpdate(rejected, output);
    return fail(RGN_NAVIGATION_BUDGET_EXCEEDED,
                "Ground streaming input triangle budget exceeded before conversion");
}

#endif

void copyRegion(const NavigationRegionResult& region, RgnNavigationEngineRegionInfo& output) {
    output.handle = convertHandle(region.region);
    output.domain = region.domain.value();
    output.bounds = {convert(region.bounds.min), convert(region.bounds.max)};
}

RgnNavigationStatus regionResult(const NavigationRegionResult& result,
                                 RgnNavigationEngineRegionInfo* output) noexcept {
    const RgnNavigationStatus status = convertEngineStatus(result.status);
    if (status != RGN_NAVIGATION_SUCCESS)
        return fail(status,
                    result.message.empty() ? "navigation region operation failed" : result.message);
    copyRegion(result, *output);
    return RGN_NAVIGATION_SUCCESS;
}

#if defined(RGN_HAS_GROUND)
// Create/replace share input conversion and ownership. Only Engine publishes the prepared
// provider; a refused conversion/build never writes output or changes a registered region.
RgnNavigationStatus publishGroundRegion(NavigationEngine& engine,
                                        std::optional<NavigationRegionHandle> replacement,
                                        const RgnTriangle* triangles,
                                        uint64_t triangleCount,
                                        const RgnAabb& bounds,
                                        const RgnGroundNavigationSettings* settings,
                                        RgnNavigationEngineRegionInfo* output) {
    auto convertedTriangles = convertTriangles(triangles, triangleCount);
    const auto convertedSettings = convertGroundSettings(settings);
    const Aabb convertedBounds{convert(bounds.min), convert(bounds.max)};
    if (!convertedTriangles || !convertedSettings || !convertedBounds.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid ground geometry or settings");
    TriangleSoup geometry(std::move(*convertedTriangles));
    const auto result =
        replacement
            ? engine.replaceGround(*replacement, geometry, convertedBounds, *convertedSettings)
            : engine.buildGround(geometry, convertedBounds, *convertedSettings);
    return regionResult(result, output);
}
#endif

} // namespace
} // namespace rgn::ffi_detail

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_add_volume(RgnNavigationEngine* engine,
                                 const RgnNavigationVolume* volume,
                                 RgnNavigationEngineRegionInfo* output_region) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !volume || !volume->value
        || !validStructure(output_region, engineRegionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine volume request");
    return protect(
        [&]() { return regionResult(engine->value->addVolume(volume->value), output_region); });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_volume(RgnNavigationEngine* engine,
                                   const RgnTriangle* triangles,
                                   uint64_t triangle_count,
                                   const RgnNavigationVolumeCreateInfo* settings,
                                   RgnNavigationEngineRegionInfo* output_region) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !validStructure(settings, volumeCreateInfoSize)
        || !validVolumeExtension(*settings) || !validStructure(output_region, engineRegionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine volume build request");
    return protect([&]() -> RgnNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        const Aabb bounds{convert(settings->bounds.min), convert(settings->bounds.max)};
        const auto buildSettings = volumeBuildSettings(*settings);
        if (!convertedTriangles || !bounds.valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid volume geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(engine->value->buildVolume(geometry, bounds, buildSettings),
                            output_region);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_surface(RgnNavigationEngine* engine,
                                    const RgnTriangle* triangles,
                                    uint64_t triangle_count,
                                    const RgnSurfaceNavigationSettings* settings,
                                    RgnNavigationEngineRegionInfo* output_region) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !validStructure(output_region, engineRegionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine surface request");
    return protect([&]() -> RgnNavigationStatus {
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        const auto convertedSettings = convertSurfaceSettings(settings);
        if (!convertedTriangles || !convertedSettings)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid surface geometry or settings");
        TriangleSoup geometry(std::move(*convertedTriangles));
        return regionResult(engine->value->buildSurface(geometry, *convertedSettings),
                            output_region);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_ground(RgnNavigationEngine* engine,
                                   const RgnTriangle* triangles,
                                   uint64_t triangle_count,
                                   const RgnAabb* bounds,
                                   const RgnGroundNavigationSettings* settings,
                                   RgnNavigationEngineRegionInfo* output_region) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !bounds
        || !validStructure(output_region, engineRegionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground request");
    return protect([&]() -> RgnNavigationStatus {
        return publishGroundRegion(*engine->value,
                                   std::nullopt,
                                   triangles,
                                   triangle_count,
                                   *bounds,
                                   settings,
                                   output_region);
    });
#else
    (void)engine;
    (void)triangles;
    (void)triangle_count;
    (void)bounds;
    (void)settings;
    (void)output_region;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_replace_ground(RgnNavigationEngine* engine,
                                     const RgnNavigationEngineHandle* region,
                                     const RgnTriangle* triangles,
                                     uint64_t triangle_count,
                                     const RgnAabb* bounds,
                                     const RgnGroundNavigationSettings* settings,
                                     RgnNavigationEngineRegionInfo* output_region) {
    using namespace rgn::ffi_detail;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid() || !bounds
        || !validStructure(output_region, engineRegionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine ground replacement request");
    return protect([&]() -> RgnNavigationStatus {
        return publishGroundRegion(*engine->value,
                                   regionHandle(*region),
                                   triangles,
                                   triangle_count,
                                   *bounds,
                                   settings,
                                   output_region);
    });
#else
    (void)engine;
    (void)region;
    (void)triangles;
    (void)triangle_count;
    (void)bounds;
    (void)settings;
    (void)output_region;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_ground_stream(RgnNavigationEngine* engine,
                                          const RgnTriangle* triangles,
                                          uint64_t triangle_count,
                                          const RgnAabb* bounds,
                                          const RgnGroundNavigationSettings* ground_settings,
                                          const RgnGroundStreamingSettings* streaming_settings,
                                          RgnNavigationEngineRegionInfo* output_region,
                                          RgnGroundStreamingUpdate* output_update) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !bounds || !validStructure(output_region, engineRegionInfoSize)
        || !validStructure(output_update, groundStreamingUpdateSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream build request");
    return protect([&]() -> RgnNavigationStatus {
        const auto convertedGround = convertGroundSettings(ground_settings);
        const auto convertedStreaming = convertStreamingSettings(streaming_settings);
        const auto convertedPolicy = convertRegionPolicy(streaming_settings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedGround || !convertedStreaming || !convertedPolicy || !convertedBounds.valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "invalid Ground stream geometry or settings");
        if (const auto rejected = validateStreamTriangleCount(
                triangles, triangle_count, *convertedStreaming, *output_update))
            return *rejected;
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        if (!convertedTriangles)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangles");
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
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_synchronize_ground_stream(
    RgnNavigationEngine* engine,
    const RgnNavigationEngineHandle* region,
    const RgnTriangle* triangles,
    uint64_t triangle_count,
    const RgnAabb* bounds,
    const RgnGroundNavigationSettings* ground_settings,
    const RgnGroundStreamingSettings* streaming_settings,
    RgnGroundStreamingUpdate* output_update) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid() || !bounds
        || !validStructure(output_update, groundStreamingUpdateSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream synchronization");
    return protect([&]() -> RgnNavigationStatus {
        const auto convertedGround = convertGroundSettings(ground_settings);
        const auto convertedStreaming = convertStreamingSettings(streaming_settings);
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedGround || !convertedStreaming || !convertedBounds.valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                        "invalid Ground stream geometry or settings");
        if (const auto rejected = validateStreamTriangleCount(
                triangles, triangle_count, *convertedStreaming, *output_update))
            return *rejected;
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        if (!convertedTriangles)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream triangles");
        TriangleSoup geometry(std::move(*convertedTriangles));
        const GroundStreamingUpdate update =
            engine->value->synchronizeGroundStream(regionHandle(*region),
                                                   geometry,
                                                   convertedBounds,
                                                   *convertedGround,
                                                   *convertedStreaming);
        writeStreamingUpdate(update, *output_update);
        const RgnNavigationStatus status = streamingStatus(update.status);
        return status == RGN_NAVIGATION_SUCCESS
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
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_get_ground_stream_state(const RgnNavigationEngine* engine,
                                              const RgnNavigationEngineHandle* region,
                                              RgnGroundStreamingState* output_state) {
    using namespace rgn::ffi_detail;
#if defined(RGN_HAS_GROUND)
    if (!engine || !engine->value || !region || !regionHandle(*region).valid()
        || !validStructure(output_state, groundStreamingStateSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground stream state request");
    return protect([&]() -> RgnNavigationStatus {
        const auto state = engine->value->groundStreamState(regionHandle(*region));
        if (!state)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "region is stale or not a Ground stream");
        output_state->revision = state->revision;
        output_state->active_tile_count = state->activeTileCount;
        output_state->coarse_tile_count = state->coarseTileCount;
        output_state->pending_refinement_count = state->pendingRefinementCount;
        output_state->refinement_status = streamingStatus(state->refinementStatus);
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    (void)engine;
    (void)region;
    (void)output_state;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "Ground streaming is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_build_ground_lod(RgnNavigationEngine* engine,
                                       const RgnTriangle* triangles,
                                       uint64_t triangle_count,
                                       const RgnAabb* bounds,
                                       const RgnGroundLodLevelRequest* const* levels,
                                       uint64_t level_count,
                                       RgnGroundLodResultInfo* output_info) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!validStructure(output_info, sizeof(RgnGroundLodResultInfo)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD diagnostics buffer");
    output_info->stage = RGN_GROUND_LOD_VALIDATION;
    output_info->reserved = 0;
    output_info->failed_level = UINT64_MAX;
    output_info->attempted_level_count = 0;
    output_info->input_triangle_count = 0;
    if (!engine || !engine->value || !bounds || !levels || level_count == 0
        || level_count > std::numeric_limits<std::size_t>::max() / sizeof(*levels))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD request");
    for (std::size_t index = 0; index < level_count; ++index) {
        const auto* level = levels[index];
        if (!validStructure(level, sizeof(RgnGroundLodLevelRequest))
            || !validStructure(level->output_region, engineRegionInfoSize)
            || !validStructure(level->output_update, groundStreamingUpdateSize)) {
            output_info->failed_level = index;
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD level buffers");
        }
    }
    for (std::size_t index = 0; index < level_count; ++index) {
        auto* region = levels[index]->output_region;
        auto* update = levels[index]->output_update;
        RgnNavigationEngineRegionInfo clearedRegion = RGN_NAVIGATION_ENGINE_REGION_INFO_INIT;
        RgnGroundStreamingUpdate clearedUpdate = RGN_GROUND_STREAMING_UPDATE_INIT;
        clearedRegion.struct_size = region->struct_size;
        clearedUpdate.struct_size = update->struct_size;
        *region = clearedRegion;
        *update = clearedUpdate;
    }
#if defined(RGN_HAS_GROUND)
    return protect([&]() -> RgnNavigationStatus {
        const Aabb convertedBounds{convert(bounds->min), convert(bounds->max)};
        if (!convertedBounds.valid() || (triangle_count && !triangles)
            || triangle_count > std::numeric_limits<std::size_t>::max() / sizeof(Triangle))
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD geometry");
        std::vector<NavigationGroundLodLevel> converted;
        converted.reserve(static_cast<std::size_t>(level_count));
        std::size_t limit = std::numeric_limits<std::size_t>::max();
        for (std::size_t index = 0; index < level_count; ++index) {
            const auto ground = convertGroundSettings(levels[index]->ground);
            const auto streaming = convertStreamingSettings(levels[index]->streaming);
            const auto policy = convertRegionPolicy(levels[index]->streaming);
            if (!ground || !streaming || !policy) {
                output_info->failed_level = index;
                return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD level settings");
            }
            limit = std::min(limit, streaming->maximumInputTriangles);
            converted.push_back({*ground, *streaming, *policy});
        }
        output_info->stage = RGN_GROUND_LOD_CAPTURE;
        if (triangle_count > limit) {
            output_info->input_triangle_count = static_cast<uint64_t>(limit) + 1;
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED,
                        "Ground LOD input triangle budget exceeded before conversion");
        }
        auto convertedTriangles = convertTriangles(triangles, triangle_count);
        if (!convertedTriangles)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid Ground LOD triangles");
        TriangleSoup geometry(std::move(*convertedTriangles));
        const auto result = engine->value->buildGroundLod(geometry, convertedBounds, converted);
        output_info->stage = static_cast<RgnGroundLodStage>(result.stage);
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
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    (void)triangles;
    (void)triangle_count;
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "Ground LOD is not enabled in this build");
#endif
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_engine_remove_region(
    RgnNavigationEngine* engine, const RgnNavigationEngineHandle* region) {
    using namespace rgn::ffi_detail;
    if (!engine || !engine->value || !region || !regionHandle(*region).valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid engine region handle");
    return protect([&]() -> RgnNavigationStatus {
        return engine->value->removeRegion(regionHandle(*region))
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "unknown or stale engine region");
    });
}

} // extern "C"
