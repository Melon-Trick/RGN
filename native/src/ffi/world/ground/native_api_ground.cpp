#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/native_api.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/ground/ground_conversion.h>
#include <beyond_the_stars/ffi/world/ground/ground_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/foundation/navigation_types.h>
    #include <beyond_the_stars/world/geometry/triangle_soup.h>
#endif

#include <vector>

namespace beyond_the_stars::ffi_detail {

#if defined(BEYONDTHESTARS_HAS_GROUND)
std::optional<GroundBuildSettings>
convertGroundSettings(const BtsGroundNavigationSettings* settings) noexcept {
    if (!validStructure(settings, groundSettingsSize)
        || settings->maximum_triangles > std::numeric_limits<std::size_t>::max()
        || settings->maximum_cell_count > std::numeric_limits<std::size_t>::max()
        || settings->maximum_path_polygons > std::numeric_limits<std::size_t>::max()
        || settings->maximum_straight_path_points > std::numeric_limits<std::size_t>::max())
        return std::nullopt;

    GroundBuildSettings converted;
    converted.cellSize = settings->cell_size;
    converted.cellHeight = settings->cell_height;
    converted.maximumWalkableSlopeDegrees = settings->maximum_walkable_slope_degrees;
    converted.agentHeight = settings->agent_height;
    converted.agentRadius = settings->agent_radius;
    converted.maximumClimb = settings->maximum_climb;
    converted.maximumEdgeLength = settings->maximum_edge_length;
    converted.maximumEdgeError = settings->maximum_edge_error;
    converted.minimumRegionSize = settings->minimum_region_size;
    converted.mergedRegionSize = settings->merged_region_size;
    converted.maximumVerticesPerPolygon = settings->maximum_vertices_per_polygon;
    converted.detailSampleDistance = settings->detail_sample_distance;
    converted.detailSampleMaximumError = settings->detail_sample_maximum_error;
    converted.spanMergeThreshold = settings->span_merge_threshold;
    converted.maximumTriangles = static_cast<std::size_t>(settings->maximum_triangles);
    converted.maximumCellCount = static_cast<std::size_t>(settings->maximum_cell_count);
    converted.maximumPathPolygons = static_cast<std::size_t>(settings->maximum_path_polygons);
    converted.maximumStraightPathPoints =
        static_cast<std::size_t>(settings->maximum_straight_path_points);
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_jump_rise),
                 sizeof(settings->maximum_jump_rise)))
        converted.maximumJumpRise = settings->maximum_jump_rise;
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_jump_distance),
                 sizeof(settings->maximum_jump_distance)))
        converted.maximumJumpDistance = settings->maximum_jump_distance;
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_generated_links),
                 sizeof(settings->maximum_generated_links))) {
        if (settings->maximum_generated_links > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.maximumGeneratedLinks =
            static_cast<std::size_t>(settings->maximum_generated_links);
    }
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_fall_distance),
                 sizeof(settings->maximum_fall_distance)))
        converted.maximumFallDistance = settings->maximum_fall_distance;
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, candidate_link_oversampling),
                 sizeof(settings->candidate_link_oversampling))) {
        if (settings->candidate_link_oversampling > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.candidateLinkOversampling =
            static_cast<std::size_t>(settings->candidate_link_oversampling);
    }
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_candidate_links),
                 sizeof(settings->maximum_candidate_links))) {
        if (settings->maximum_candidate_links > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.maximumCandidateLinks =
            static_cast<std::size_t>(settings->maximum_candidate_links);
    }
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_rejected_link_diagnostics),
                 sizeof(settings->maximum_rejected_link_diagnostics))) {
        if (settings->maximum_rejected_link_diagnostics > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.maximumRejectedLinkDiagnostics =
            static_cast<std::size_t>(settings->maximum_rejected_link_diagnostics);
    }
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, region_partitioning),
                 sizeof(settings->region_partitioning))) {
        switch (settings->region_partitioning) {
            case BTS_GROUND_REGION_PARTITIONING_WATERSHED:
                converted.regionPartitioning = GroundRegionPartitioning::watershed;
                break;
            case BTS_GROUND_REGION_PARTITIONING_MONOTONE:
                converted.regionPartitioning = GroundRegionPartitioning::monotone;
                break;
            case BTS_GROUND_REGION_PARTITIONING_LAYERS:
                converted.regionPartitioning = GroundRegionPartitioning::layers;
                break;
            default:
                return std::nullopt;
        }
    }
    if (hasField(settings,
                 offsetof(BtsGroundNavigationSettings, maximum_inspection_cells),
                 sizeof(settings->maximum_inspection_cells))) {
        if (settings->maximum_inspection_cells > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        converted.maximumInspectionCells =
            static_cast<std::size_t>(settings->maximum_inspection_cells);
    }
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

void writeGroundInfo(BtsGroundNavigationInfo& output, const GroundField& field) noexcept {
    output.bounds = {convert(field.bounds.min), convert(field.bounds.max)};
    output.width = field.width;
    output.depth = field.depth;
    output.triangle_count = field.triangleCount;
    output.walkable_triangle_count = field.walkableTriangleCount;
    output.span_count = field.spanCount;
    output.polygon_count = field.polygonCount;
    if (hasField(&output,
                 offsetof(BtsGroundNavigationInfo, generated_link_count),
                 sizeof(output.generated_link_count)))
        output.generated_link_count = field.generatedLinkCount;
    if (!hasField(&output,
                  offsetof(BtsGroundNavigationInfo, total_nanoseconds),
                  sizeof(output.total_nanoseconds)))
        return;
    output.geometry_nanoseconds = field.timings.geometryNanoseconds;
    output.rasterization_nanoseconds = field.timings.rasterizationNanoseconds;
    output.regions_nanoseconds = field.timings.regionsNanoseconds;
    output.contours_nanoseconds = field.timings.contoursNanoseconds;
    output.polygon_mesh_nanoseconds = field.timings.polygonMeshNanoseconds;
    output.detail_mesh_nanoseconds = field.timings.detailMeshNanoseconds;
    output.links_nanoseconds = field.timings.linksNanoseconds;
    output.navigation_data_nanoseconds = field.timings.navigationDataNanoseconds;
    output.total_nanoseconds = field.timings.totalNanoseconds;
}

namespace {

BtsNavigationStatus groundBuildStatus(const GroundBuildResult& result) noexcept {
    switch (result.status) {
        case GroundBuildStatus::success:
            return BTS_NAVIGATION_SUCCESS;
        case GroundBuildStatus::emptySurface:
            return BTS_NAVIGATION_BUILD_FAILED;
        case GroundBuildStatus::invalidInput:
            return BTS_NAVIGATION_INVALID_ARGUMENT;
        case GroundBuildStatus::budgetExceeded:
            return BTS_NAVIGATION_BUDGET_EXCEEDED;
        case GroundBuildStatus::allocationFailure:
            return BTS_NAVIGATION_OUT_OF_MEMORY;
        case GroundBuildStatus::rasterizationFailure:
        case GroundBuildStatus::navigationMeshFailure:
            return BTS_NAVIGATION_BUILD_FAILED;
    }
    return BTS_NAVIGATION_INTERNAL_ERROR;
}

BtsGroundDebugQueryState convertGroundDebugState(GroundDebugQueryState state) noexcept {
    switch (state) {
        case GroundDebugQueryState::none:
            return BTS_GROUND_DEBUG_QUERY_NONE;
        case GroundDebugQueryState::startProjectionFailed:
            return BTS_GROUND_DEBUG_QUERY_START_PROJECTION_FAILED;
        case GroundDebugQueryState::goalProjectionFailed:
            return BTS_GROUND_DEBUG_QUERY_GOAL_PROJECTION_FAILED;
        case GroundDebugQueryState::corridorFailed:
            return BTS_GROUND_DEBUG_QUERY_CORRIDOR_FAILED;
        case GroundDebugQueryState::corridorPartial:
            return BTS_GROUND_DEBUG_QUERY_CORRIDOR_PARTIAL;
        case GroundDebugQueryState::budgetExceeded:
            return BTS_GROUND_DEBUG_QUERY_BUDGET_EXCEEDED;
        case GroundDebugQueryState::pathExtractionFailed:
            return BTS_GROUND_DEBUG_QUERY_PATH_EXTRACTION_FAILED;
        case GroundDebugQueryState::success:
            return BTS_GROUND_DEBUG_QUERY_SUCCESS;
    }
    return BTS_GROUND_DEBUG_QUERY_NONE;
}

BtsGroundPathExtractionFailure
convertGroundExtractionFailure(GroundPathExtractionFailure failure) noexcept {
    switch (failure) {
        case GroundPathExtractionFailure::none:
            return BTS_GROUND_EXTRACTION_NONE;
        case GroundPathExtractionFailure::straightPathQuery:
            return BTS_GROUND_EXTRACTION_STRAIGHT_PATH_QUERY;
        case GroundPathExtractionFailure::straightPathPartial:
            return BTS_GROUND_EXTRACTION_STRAIGHT_PATH_PARTIAL;
        case GroundPathExtractionFailure::straightPathPointBudget:
            return BTS_GROUND_EXTRACTION_STRAIGHT_PATH_POINT_BUDGET;
        case GroundPathExtractionFailure::emptyStraightPath:
            return BTS_GROUND_EXTRACTION_EMPTY_STRAIGHT_PATH;
        case GroundPathExtractionFailure::unresolvedOffMeshConnection:
            return BTS_GROUND_EXTRACTION_UNRESOLVED_OFF_MESH_CONNECTION;
        case GroundPathExtractionFailure::offMeshEndpointExtraction:
            return BTS_GROUND_EXTRACTION_OFF_MESH_ENDPOINT;
        case GroundPathExtractionFailure::traversalEnvelope:
            return BTS_GROUND_EXTRACTION_TRAVERSAL_ENVELOPE;
        case GroundPathExtractionFailure::surfaceProjection:
            return BTS_GROUND_EXTRACTION_SURFACE_PROJECTION;
        case GroundPathExtractionFailure::verticalDiscontinuity:
            return BTS_GROUND_EXTRACTION_VERTICAL_DISCONTINUITY;
        case GroundPathExtractionFailure::outputPointBudget:
            return BTS_GROUND_EXTRACTION_OUTPUT_POINT_BUDGET;
    }
    return BTS_GROUND_EXTRACTION_NONE;
}

} // namespace
#endif

} // namespace beyond_the_stars::ffi_detail

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_ground_navigation_create(const BtsTriangle* triangles,
                             uint64_t triangleCount,
                             const BtsAabb* bounds,
                             const BtsGroundNavigationSettings* settings,
                             BtsGroundNavigation** outputNavigation) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputNavigation)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output ground navigation is null");
    *outputNavigation = nullptr;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if ((triangleCount != 0 && !triangles) || !bounds
        || triangleCount > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground geometry");
    const Aabb nativeBounds{convert(bounds->min), convert(bounds->max)};
    const auto nativeSettings = convertGroundSettings(settings);
    if (!nativeBounds.valid() || !nativeSettings)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground navigation settings");

    return protect([&]() -> BtsNavigationStatus {
        std::vector<Triangle> nativeTriangles;
        nativeTriangles.reserve(static_cast<std::size_t>(triangleCount));
        for (std::size_t index = 0; index < static_cast<std::size_t>(triangleCount); ++index) {
            const Triangle triangle{
                convert(triangles[index].a),
                convert(triangles[index].b),
                convert(triangles[index].c),
            };
            if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "ground triangle is not finite");
            nativeTriangles.push_back(triangle);
        }
        TriangleSoup geometry(std::move(nativeTriangles));
        auto provider = std::make_unique<GroundNavigationProvider>();
        const GroundBuildResult result = provider->build(geometry, nativeBounds, *nativeSettings);
        const BtsNavigationStatus status = groundBuildStatus(result);
        if (status != BTS_NAVIGATION_SUCCESS)
            return fail(status,
                        result.message.empty() ? "ground navigation build failed" : result.message);
        auto navigation = std::make_unique<BtsGroundNavigation>();
        navigation->value = std::move(provider);
        *outputNavigation = navigation.release();
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)triangles;
    (void)triangleCount;
    (void)bounds;
    (void)settings;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

void BTS_NATIVE_CALL bts_ground_navigation_destroy(BtsGroundNavigation* navigation) {
    delete navigation;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_ground_navigation_get_info(
    const BtsGroundNavigation* navigation, BtsGroundNavigationInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!navigation || !navigation->value || !validStructure(outputInfo, groundInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground navigation info request");
    writeGroundInfo(*outputInfo, navigation->value->field());
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)navigation;
    (void)outputInfo;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_ground_navigation_find_path(const BtsGroundNavigation* navigation,
                                const BtsNavigationPathQuery* query,
                                BtsNavigationPath** outputPath) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!navigation || !navigation->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground navigation handle");
    const auto options = convertQuery(query);
    if (!options)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground path query");
    return protect([&]() {
        return createPath(
            navigation->value->findPath(convert(query->start), convert(query->goal), *options),
            outputPath);
    });
#else
    (void)navigation;
    (void)query;
    (void)outputPath;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_ground_navigation_capture_debug(
    const BtsGroundNavigation* navigation, BtsGroundDebugSnapshot** outputSnapshot) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputSnapshot)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output ground debug snapshot is null");
    *outputSnapshot = nullptr;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!navigation || !navigation->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground navigation handle");
    return protect([&]() {
        auto snapshot = std::make_unique<BtsGroundDebugSnapshot>();
        snapshot->value = navigation->value->debugSnapshot();
        *outputSnapshot = snapshot.release();
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    (void)navigation;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

void BTS_NATIVE_CALL bts_ground_debug_snapshot_destroy(BtsGroundDebugSnapshot* snapshot) {
    delete snapshot;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_info(
    const BtsGroundDebugSnapshot* snapshot, BtsGroundDebugSnapshotInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!snapshot || !validStructure(outputInfo, groundDebugInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground debug info request");
    const auto& value = snapshot->value;
    outputInfo->query_state = convertGroundDebugState(value.queryState);
    outputInfo->extraction_failure = convertGroundExtractionFailure(value.extractionFailure);
    outputInfo->has_projected_start = value.hasProjectedStart ? 1U : 0U;
    outputInfo->has_projected_goal = value.hasProjectedGoal ? 1U : 0U;
    outputInfo->query_start = convert(value.queryStart);
    outputInfo->query_goal = convert(value.queryGoal);
    outputInfo->projected_start = convert(value.projectedStart);
    outputInfo->projected_goal = convert(value.projectedGoal);
    outputInfo->tile_count = value.tiles.size();
    outputInfo->polygon_count = value.polygons.size();
    outputInfo->link_count = value.links.size();
    outputInfo->corridor_polygon_count = value.corridorPolygonCount;
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)snapshot;
    (void)outputInfo;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_tile(
    const BtsGroundDebugSnapshot* snapshot, uint64_t index, BtsGroundDebugTile* outputTile) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!snapshot || !validStructure(outputTile, groundDebugTileSize)
        || index >= snapshot->value.tiles.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground debug tile request");
    const auto& value = snapshot->value.tiles[static_cast<std::size_t>(index)];
    outputTile->bounds = {convert(value.bounds.min), convert(value.bounds.max)};
    outputTile->grid_x = value.gridX;
    outputTile->grid_y = value.gridY;
    outputTile->layer = value.layer;
    outputTile->first_polygon = value.firstPolygon;
    outputTile->polygon_count = value.polygonCount;
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)snapshot;
    (void)index;
    (void)outputTile;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_polygon(
    const BtsGroundDebugSnapshot* snapshot, uint64_t index, BtsGroundDebugPolygon* outputPolygon) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!snapshot || !validStructure(outputPolygon, groundDebugPolygonSize)
        || index >= snapshot->value.polygons.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground debug polygon request");
    const auto& value = snapshot->value.polygons[static_cast<std::size_t>(index)];
    for (std::size_t vertex = 0; vertex < value.vertexCount; ++vertex)
        outputPolygon->vertices[vertex] = convert(value.vertices[vertex]);
    outputPolygon->reference = value.reference;
    outputPolygon->vertex_count = static_cast<uint32_t>(value.vertexCount);
    outputPolygon->flags =
        (value.explored ? static_cast<uint32_t>(BTS_GROUND_DEBUG_POLYGON_EXPLORED) : 0U)
        | (value.corridor ? static_cast<uint32_t>(BTS_GROUND_DEBUG_POLYGON_CORRIDOR) : 0U)
        | (value.start ? static_cast<uint32_t>(BTS_GROUND_DEBUG_POLYGON_START) : 0U)
        | (value.goal ? static_cast<uint32_t>(BTS_GROUND_DEBUG_POLYGON_GOAL) : 0U)
        | (value.frontier ? static_cast<uint32_t>(BTS_GROUND_DEBUG_POLYGON_FRONTIER) : 0U);
    outputPolygon->area = value.area;
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)snapshot;
    (void)index;
    (void)outputPolygon;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL bts_ground_debug_snapshot_get_link(
    const BtsGroundDebugSnapshot* snapshot, uint64_t index, BtsGroundDebugLink* outputLink) {
    using namespace beyond_the_stars::ffi_detail;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!snapshot || !validStructure(outputLink, groundDebugLinkSize)
        || index >= snapshot->value.links.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid ground debug link request");
    const auto& value = snapshot->value.links[static_cast<std::size_t>(index)];
    outputLink->start = convert(value.start);
    outputLink->end = convert(value.end);
    outputLink->radius = value.radius;
    outputLink->identifier = value.identifier;
    outputLink->flags =
        (value.bidirectional ? static_cast<uint32_t>(BTS_GROUND_DEBUG_LINK_BIDIRECTIONAL) : 0U)
        | (value.corridor ? static_cast<uint32_t>(BTS_GROUND_DEBUG_LINK_CORRIDOR) : 0U)
        | (value.startAttached ? static_cast<uint32_t>(BTS_GROUND_DEBUG_LINK_START_ATTACHED) : 0U)
        | (value.endAttached ? static_cast<uint32_t>(BTS_GROUND_DEBUG_LINK_END_ATTACHED) : 0U)
        | static_cast<uint32_t>(BTS_GROUND_DEBUG_LINK_ATTACHMENT_KNOWN);
    return BTS_NAVIGATION_SUCCESS;
#else
    (void)snapshot;
    (void)index;
    (void)outputLink;
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground navigation is not enabled in this build");
#endif
}

} // extern "C"
