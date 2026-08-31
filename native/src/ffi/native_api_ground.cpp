#include <beyond_the_stars/ffi/native_api_internal.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/foundation/navigation_types.h>
    #include <beyond_the_stars/navigation/geometry/triangle_soup.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <limits>
#include <memory>
#include <vector>

namespace beyond_the_stars::ffi_detail {
namespace {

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
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

BtsNavigationStatus groundBuildStatus(const GroundBuildResult& result) noexcept {
    switch (result.status) {
        case GroundBuildStatus::success:
            return BTS_NAVIGATION_SUCCESS;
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
#endif

} // namespace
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
    const auto& field = navigation->value->field();
    outputInfo->bounds = {convert(field.bounds.min), convert(field.bounds.max)};
    outputInfo->width = field.width;
    outputInfo->depth = field.depth;
    outputInfo->triangle_count = field.triangleCount;
    outputInfo->walkable_triangle_count = field.walkableTriangleCount;
    outputInfo->span_count = field.spanCount;
    outputInfo->polygon_count = field.polygonCount;
    if (hasField(outputInfo,
                 offsetof(BtsGroundNavigationInfo, generated_link_count),
                 sizeof(outputInfo->generated_link_count)))
        outputInfo->generated_link_count = field.generatedLinkCount;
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

} // extern "C"
