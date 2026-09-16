#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/traversal/ground_traversal_link_builder.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ground_builder.h>
#include <ground_query.h>
#include <ground_query_allocation.h>
#include <ground_query_mesh.h>
#include <ground_query_mesh_builder.h>
#include <ground_query_status.h>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

struct GeometryData {
    std::vector<float> vertices;
    std::vector<int> indices;
};

using BuildClock = std::chrono::steady_clock;

[[nodiscard]] std::uint64_t elapsedNanoseconds(BuildClock::time_point started) noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(BuildClock::now() - started).count());
}

[[nodiscard]] GroundBuildResult fail(GroundBuildStatus status, std::string_view message) {
    return {status, {}, std::string(message)};
}

[[nodiscard]] bool validPartitioning(GroundRegionPartitioning partitioning) noexcept {
    switch (partitioning) {
        case GroundRegionPartitioning::watershed:
        case GroundRegionPartitioning::monotone:
        case GroundRegionPartitioning::layers:
            return true;
    }
    return false;
}

[[nodiscard]] std::optional<GeometryData> collectGeometry(const GeometryProvider& geometry,
                                                          const GroundBuildSettings& settings,
                                                          GroundBuildResult& failure) {
    GeometryData data;
    bool exceeded{};
    visitGeometryTriangles(geometry, [&](const Triangle& triangle) {
        if (data.indices.size() / 3U >= settings.maximumTriangles
            || data.indices.size() / 3U
                   >= static_cast<std::size_t>(std::numeric_limits<int>::max() / 3)) {
            exceeded = true;
            return;
        }
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            return;
        const int base = static_cast<int>(data.vertices.size() / 3U);
        for (const Vec3 point : {triangle.a, triangle.b, triangle.c}) {
            data.vertices.push_back(point.x);
            data.vertices.push_back(point.z);
            data.vertices.push_back(point.y);
        }
        data.indices.push_back(base);
        data.indices.push_back(base + 2);
        data.indices.push_back(base + 1);
    });
    if (exceeded) {
        failure =
            fail(GroundBuildStatus::budgetExceeded, "geometry exceeds explicit triangle budget");
        return std::nullopt;
    }
    if (data.indices.empty()) {
        failure = fail(GroundBuildStatus::invalidInput, "geometry contains no valid triangles");
        return std::nullopt;
    }
    return data;
}

[[nodiscard]] bool
gridWithinBudget(Aabb bounds, const GroundBuildSettings& settings, int& width, int& depth) {
    const double preciseCellSize = static_cast<double>(settings.cellSize);
    const double requestedWidth = std::ceil(static_cast<double>(bounds.size().x) / preciseCellSize);
    const double requestedDepth = std::ceil(static_cast<double>(bounds.size().y) / preciseCellSize);
    if (!std::isfinite(requestedWidth) || !std::isfinite(requestedDepth) || requestedWidth <= 0.0
        || requestedDepth <= 0.0
        || requestedWidth > static_cast<double>(std::numeric_limits<int>::max())
        || requestedDepth > static_cast<double>(std::numeric_limits<int>::max())
        || requestedWidth * requestedDepth > static_cast<double>(settings.maximumCellCount))
        return false;
    const float minimum[3]{bounds.min.x, bounds.min.z, bounds.min.y};
    const float maximum[3]{bounds.max.x, bounds.max.z, bounds.max.y};
    btsGroundBuildCalcGridSize(minimum, maximum, settings.cellSize, &width, &depth);
    return width > 0 && depth > 0;
}

[[nodiscard]] bool initializeTiledMesh(btsGroundQueryNavMesh& mesh,
                                       unsigned char* navigationData,
                                       int navigationDataSize,
                                       const btsGroundQueryNavMeshCreateParams& tile,
                                       Aabb bounds) {
    btsGroundQueryNavMeshParams parameters{};
    parameters.orig[0] = bounds.min.x;
    parameters.orig[1] = bounds.min.z;
    parameters.orig[2] = bounds.min.y;
    parameters.tileWidth = std::max(bounds.size().x, tile.cs);
    parameters.tileHeight = std::max(bounds.size().y, tile.cs);
    parameters.maxTiles = 1;
    parameters.maxPolys = tile.polyCount + tile.offMeshConCount;
    if (parameters.maxPolys <= 0 || btsGroundQueryStatusFailed(mesh.init(&parameters)))
        return false;
    return !btsGroundQueryStatusFailed(mesh.addTile(
        navigationData, navigationDataSize, BTS_GROUND_QUERY_TILE_FREE_DATA, 0, nullptr));
}

struct HeightfieldDeleter {
    void operator()(btsGroundBuildHeightfield* value) const {
        btsGroundBuildFreeHeightField(value);
    }
};
struct CompactHeightfieldDeleter {
    void operator()(btsGroundBuildCompactHeightfield* value) const {
        btsGroundBuildFreeCompactHeightfield(value);
    }
};
struct ContourSetDeleter {
    void operator()(btsGroundBuildContourSet* value) const {
        btsGroundBuildFreeContourSet(value);
    }
};
struct PolyMeshDeleter {
    void operator()(btsGroundBuildPolyMesh* value) const {
        btsGroundBuildFreePolyMesh(value);
    }
};
struct PolyMeshDetailDeleter {
    void operator()(btsGroundBuildPolyMeshDetail* value) const {
        btsGroundBuildFreePolyMeshDetail(value);
    }
};

} // namespace

bool GroundBuildSettings::valid() const noexcept {
    return std::isfinite(cellSize) && cellSize > 0.0F && std::isfinite(cellHeight)
           && cellHeight > 0.0F && std::isfinite(maximumWalkableSlopeDegrees)
           && maximumWalkableSlopeDegrees >= 0.0F && maximumWalkableSlopeDegrees < 90.0F
           && std::isfinite(agentHeight) && agentHeight > 0.0F && std::isfinite(agentRadius)
           && agentRadius >= 0.0F && std::isfinite(maximumClimb) && maximumClimb >= 0.0F
           && std::isfinite(maximumJumpRise) && maximumJumpRise >= maximumClimb
           && std::isfinite(maximumJumpDistance) && maximumJumpDistance >= 0.0F
           && std::isfinite(maximumFallDistance) && maximumFallDistance >= 0.0F
           && std::isfinite(maximumEdgeLength) && maximumEdgeLength >= 0.0F
           && std::isfinite(maximumEdgeError) && maximumEdgeError >= 0.0F && minimumRegionSize >= 0
           && mergedRegionSize >= 0 && validPartitioning(regionPartitioning)
           && maximumVerticesPerPolygon >= 3
           && maximumVerticesPerPolygon <= BTS_GROUND_QUERY_VERTS_PER_POLYGON
           && std::isfinite(detailSampleDistance) && detailSampleDistance >= 0.0F
           && std::isfinite(detailSampleMaximumError) && detailSampleMaximumError >= 0.0F
           && spanMergeThreshold >= 0 && maximumTriangles > 0 && maximumCellCount > 0
           && maximumPathPolygons > 0 && maximumStraightPathPoints > 1
           && maximumPathPolygons <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && maximumStraightPathPoints <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && maximumGeneratedLinks <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && candidateLinkOversampling > 0 && maximumCandidateLinks > 0;
}

GroundBuildResult GroundNavigationProvider::build(const GeometryProvider& geometry,
                                                  Aabb bounds,
                                                  const GroundBuildSettings& settings) {
    if (!bounds.valid() || bounds.size().x <= 0.0F || bounds.size().y <= 0.0F
        || bounds.size().z <= 0.0F || !settings.valid())
        return fail(GroundBuildStatus::invalidInput, "invalid ground build input");

    const auto buildStarted = BuildClock::now();
    GroundBuildTimings timings;
    const auto geometryStarted = BuildClock::now();
    GroundBuildResult failure;
    auto geometryData = collectGeometry(geometry, settings, failure);
    if (!geometryData)
        return failure;
    timings.geometryNanoseconds = elapsedNanoseconds(geometryStarted);
    int width{};
    int depth{};
    if (!gridWithinBudget(bounds, settings, width, depth))
        return fail(GroundBuildStatus::budgetExceeded, "ground grid exceeds explicit cell budget");

    const auto rasterizationStarted = BuildClock::now();

    btsGroundBuildConfig config{};
    config.cs = settings.cellSize;
    config.ch = settings.cellHeight;
    config.walkableSlopeAngle = settings.maximumWalkableSlopeDegrees;
    config.walkableHeight = static_cast<int>(std::ceil(settings.agentHeight / config.ch));
    config.walkableClimb = static_cast<int>(std::floor(settings.maximumClimb / config.ch));
    config.walkableRadius = static_cast<int>(std::ceil(settings.agentRadius / config.cs));
    config.maxEdgeLen = static_cast<int>(settings.maximumEdgeLength / config.cs);
    config.maxSimplificationError = settings.maximumEdgeError;
    config.minRegionArea = settings.minimumRegionSize * settings.minimumRegionSize;
    config.mergeRegionArea = settings.mergedRegionSize * settings.mergedRegionSize;
    config.maxVertsPerPoly = settings.maximumVerticesPerPolygon;
    config.detailSampleDist =
        settings.detailSampleDistance < 0.9F ? 0.0F : config.cs * settings.detailSampleDistance;
    config.detailSampleMaxError = config.ch * settings.detailSampleMaximumError;
    config.width = width;
    config.height = depth;
    config.bmin[0] = bounds.min.x;
    config.bmin[1] = bounds.min.z;
    config.bmin[2] = bounds.min.y;
    config.bmax[0] = bounds.max.x;
    config.bmax[1] = bounds.max.z;
    config.bmax[2] = bounds.max.y;

    btsGroundBuildContext context(false);
    std::unique_ptr<btsGroundBuildHeightfield, HeightfieldDeleter> heightfield(
        btsGroundBuildAllocHeightfield());
    if (!heightfield
        || !btsGroundBuildCreateHeightfield(&context,
                                            *heightfield,
                                            config.width,
                                            config.height,
                                            config.bmin,
                                            config.bmax,
                                            config.cs,
                                            config.ch))
        return fail(GroundBuildStatus::allocationFailure, "ground heightfield allocation failed");

    const int triangleCount = static_cast<int>(geometryData->indices.size() / 3U);
    std::vector<unsigned char> areas(static_cast<std::size_t>(triangleCount),
                                     BTS_GROUND_BUILD_NULL_AREA);
    btsGroundBuildMarkWalkableTriangles(&context,
                                        config.walkableSlopeAngle,
                                        geometryData->vertices.data(),
                                        static_cast<int>(geometryData->vertices.size() / 3U),
                                        geometryData->indices.data(),
                                        triangleCount,
                                        areas.data());
    if (!btsGroundBuildRasterizeTriangles(&context,
                                          geometryData->vertices.data(),
                                          geometryData->indices.data(),
                                          areas.data(),
                                          triangleCount,
                                          *heightfield,
                                          settings.spanMergeThreshold))
        return fail(GroundBuildStatus::rasterizationFailure,
                    "ground triangle rasterization failed");

    std::size_t spans{};
    const std::size_t cellCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(depth);
    for (std::size_t index = 0; index < cellCount; ++index)
        for (btsGroundBuildSpan* span = heightfield->spans[index]; span; span = span->next)
            ++spans;
    std::vector<Aabb> inspectionCells;
    const std::size_t inspectionCount = std::min(spans, settings.maximumInspectionCells);
    inspectionCells.reserve(inspectionCount);
    for (int row = 0; row < depth && inspectionCells.size() < inspectionCount; ++row) {
        for (int column = 0; column < width && inspectionCells.size() < inspectionCount; ++column) {
            const auto index = static_cast<std::size_t>(row) * static_cast<std::size_t>(width)
                               + static_cast<std::size_t>(column);
            for (const auto* span = heightfield->spans[index];
                 span && inspectionCells.size() < inspectionCount; span = span->next) {
                const Vec3 minimum{config.bmin[0] + static_cast<float>(column) * config.cs,
                                   config.bmin[2] + static_cast<float>(row) * config.cs,
                                   config.bmin[1] + static_cast<float>(span->smin) * config.ch};
                inspectionCells.push_back(
                    {minimum, {minimum.x + config.cs, minimum.y + config.cs,
                               config.bmin[1] + static_cast<float>(span->smax) * config.ch}});
            }
        }
    }
    const std::size_t walkable = static_cast<std::size_t>(
        std::count(areas.begin(), areas.end(), BTS_GROUND_BUILD_WALKABLE_AREA));
    timings.rasterizationNanoseconds = elapsedNanoseconds(rasterizationStarted);

    const auto candidateLinksStarted = BuildClock::now();
    const std::size_t candidateBudget =
        std::min(settings.maximumCandidateLinks,
                 settings.maximumGeneratedLinks
                         > settings.maximumCandidateLinks / settings.candidateLinkOversampling
                     ? settings.maximumCandidateLinks
                     : settings.maximumGeneratedLinks * settings.candidateLinkOversampling);
    ground::TraversalLinkBuffer generatedCandidates =
        ground::generateTraversalLinks(*heightfield, config, settings, candidateBudget);
    timings.linksNanoseconds = elapsedNanoseconds(candidateLinksStarted);

    const auto regionsStarted = BuildClock::now();
    btsGroundBuildFilterLowHangingWalkableObstacles(&context, config.walkableClimb, *heightfield);
    btsGroundBuildFilterLedgeSpans(
        &context, config.walkableHeight, config.walkableClimb, *heightfield);
    btsGroundBuildFilterWalkableLowHeightSpans(&context, config.walkableHeight, *heightfield);

    std::unique_ptr<btsGroundBuildCompactHeightfield, CompactHeightfieldDeleter> compact(
        btsGroundBuildAllocCompactHeightfield());
    if (!compact
        || !btsGroundBuildBuildCompactHeightfield(
            &context, config.walkableHeight, config.walkableClimb, *heightfield, *compact))
        return fail(GroundBuildStatus::allocationFailure,
                    "ground compact heightfield build failed");
    heightfield.reset();
    if (config.walkableRadius > 0
        && !btsGroundBuildErodeWalkableArea(&context, config.walkableRadius, *compact))
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground walkable-region build failed");
    bool regionsBuilt{};
    switch (settings.regionPartitioning) {
        case GroundRegionPartitioning::watershed:
            regionsBuilt = btsGroundBuildBuildDistanceField(&context, *compact)
                           && btsGroundBuildBuildRegions(
                               &context, *compact, 0, config.minRegionArea, config.mergeRegionArea);
            break;
        case GroundRegionPartitioning::monotone:
            regionsBuilt = btsGroundBuildBuildRegionsMonotone(
                &context, *compact, 0, config.minRegionArea, config.mergeRegionArea);
            break;
        case GroundRegionPartitioning::layers:
            regionsBuilt =
                btsGroundBuildBuildLayerRegions(&context, *compact, 0, config.minRegionArea);
            break;
    }
    if (!regionsBuilt)
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground walkable-region build failed");
    timings.regionsNanoseconds = elapsedNanoseconds(regionsStarted);

    const auto contoursStarted = BuildClock::now();
    std::unique_ptr<btsGroundBuildContourSet, ContourSetDeleter> contours(
        btsGroundBuildAllocContourSet());
    if (!contours
        || !btsGroundBuildBuildContours(
            &context, *compact, config.maxSimplificationError, config.maxEdgeLen, *contours))
        return fail(GroundBuildStatus::navigationMeshFailure, "ground contour build failed");
    timings.contoursNanoseconds = elapsedNanoseconds(contoursStarted);
    const auto polygonMeshStarted = BuildClock::now();
    std::unique_ptr<btsGroundBuildPolyMesh, PolyMeshDeleter> polyMesh(
        btsGroundBuildAllocPolyMesh());
    if (!polyMesh
        || !btsGroundBuildBuildPolyMesh(&context, *contours, config.maxVertsPerPoly, *polyMesh))
        return fail(GroundBuildStatus::navigationMeshFailure, "ground polygon mesh build failed");
    timings.polygonMeshNanoseconds = elapsedNanoseconds(polygonMeshStarted);
    if (polyMesh->npolys == 0) {
        timings.totalNanoseconds = elapsedNanoseconds(buildStarted);
        GroundField field{bounds,
                          width,
                          depth,
                          static_cast<std::size_t>(triangleCount),
                          walkable,
                          spans,
                          0U,
                          0U,
                          timings};
        return {GroundBuildStatus::emptySurface,
                field,
                "geometry produced no walkable Ground polygons"};
    }
    const auto detailMeshStarted = BuildClock::now();
    std::unique_ptr<btsGroundBuildPolyMeshDetail, PolyMeshDetailDeleter> detail(
        btsGroundBuildAllocPolyMeshDetail());
    if (!detail
        || !btsGroundBuildBuildPolyMeshDetail(&context,
                                              *polyMesh,
                                              *compact,
                                              config.detailSampleDist,
                                              config.detailSampleMaxError,
                                              *detail))
        return fail(GroundBuildStatus::navigationMeshFailure, "ground detail mesh build failed");
    timings.detailMeshNanoseconds = elapsedNanoseconds(detailMeshStarted);

    for (int index = 0; index < polyMesh->npolys; ++index) {
        if (polyMesh->areas[index] == BTS_GROUND_BUILD_WALKABLE_AREA)
            polyMesh->areas[index] = 0;
        if (polyMesh->areas[index] == 0)
            polyMesh->flags[index] = 1;
    }
    btsGroundQueryNavMeshCreateParams parameters{};
    parameters.verts = polyMesh->verts;
    parameters.vertCount = polyMesh->nverts;
    parameters.polys = polyMesh->polys;
    parameters.polyAreas = polyMesh->areas;
    parameters.polyFlags = polyMesh->flags;
    parameters.polyCount = polyMesh->npolys;
    parameters.nvp = polyMesh->nvp;
    parameters.detailMeshes = detail->meshes;
    parameters.detailVerts = detail->verts;
    parameters.detailVertsCount = detail->nverts;
    parameters.detailTris = detail->tris;
    parameters.detailTriCount = detail->ntris;
    parameters.walkableHeight = settings.agentHeight;
    parameters.walkableRadius = settings.agentRadius;
    parameters.walkableClimb = settings.maximumClimb;
    std::copy_n(polyMesh->bmin, 3, parameters.bmin);
    std::copy_n(polyMesh->bmax, 3, parameters.bmax);
    parameters.cs = config.cs;
    parameters.ch = config.ch;
    parameters.buildBvTree = true;

    const auto attachedLinksStarted = BuildClock::now();
    auto selectedLinks =
        ground::selectAttachedTraversalLinks(generatedCandidates, parameters, settings);
    if (!selectedLinks)
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground traversal-link validation failed");
    ground::TraversalLinkBuffer generatedLinks = std::move(selectedLinks->attached);
    timings.linksNanoseconds += elapsedNanoseconds(attachedLinksStarted);
    parameters.offMeshConVerts = generatedLinks.vertices.data();
    parameters.offMeshConRad = generatedLinks.radii.data();
    parameters.offMeshConFlags = generatedLinks.flags.data();
    parameters.offMeshConAreas = generatedLinks.areas.data();
    parameters.offMeshConDir = generatedLinks.directions.data();
    parameters.offMeshConUserID = generatedLinks.identifiers.data();
    parameters.offMeshConCount = static_cast<int>(generatedLinks.size());

    const auto navigationDataStarted = BuildClock::now();
    unsigned char* navigationData{};
    int navigationDataSize{};
    const btsGroundQueryNavMeshDataStatus navigationDataStatus =
        btsGroundQueryCreateNavMeshData(&parameters, &navigationData, &navigationDataSize);
    if (navigationDataStatus != BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground navigation data build failed: reason="
                        + std::string(btsGroundQueryNavMeshDataStatusName(navigationDataStatus))
                        + ", polygons=" + std::to_string(parameters.polyCount)
                        + ", vertices=" + std::to_string(parameters.vertCount)
                        + ", detail-triangles=" + std::to_string(parameters.detailTriCount)
                        + ", links=" + std::to_string(parameters.offMeshConCount));

    // Own serialized data before any C++ allocation can throw. addTile takes ownership only on
    // success; until then every failure must release the buffer with its original allocator.
    std::unique_ptr<unsigned char, decltype(&btsGroundQueryFree)> navigationDataOwner(
        navigationData, btsGroundQueryFree);
    auto candidate = std::make_unique<Implementation>();
    candidate->mesh = btsGroundQueryAllocNavMesh();
    if (!candidate->mesh) {
        return fail(GroundBuildStatus::allocationFailure,
                    "ground navigation mesh allocation failed");
    }
    if (!initializeTiledMesh(
            *candidate->mesh, navigationData, navigationDataSize, parameters, bounds)) {
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground navigation mesh initialization failed");
    }
    // NOLINTNEXTLINE(bugprone-unused-return-value): successful addTile already owns this pointer.
    static_cast<void>(navigationDataOwner.release());
    candidate->query = btsGroundQueryAllocNavMeshQuery();
    const int queryNodes =
        static_cast<int>(std::min<std::size_t>(settings.maximumPathPolygons, 65'535));
    if (!candidate->query
        || btsGroundQueryStatusFailed(candidate->query->init(candidate->mesh, queryNodes)))
        return fail(GroundBuildStatus::allocationFailure, "ground query allocation failed");
    timings.navigationDataNanoseconds = elapsedNanoseconds(navigationDataStarted);
    timings.totalNanoseconds = elapsedNanoseconds(buildStarted);

    candidate->field = {bounds,
                        width,
                        depth,
                        static_cast<std::size_t>(triangleCount),
                        walkable,
                        spans,
                        static_cast<std::size_t>(polyMesh->npolys),
                        generatedLinks.size(),
                        timings};
    candidate->settings = settings;
    candidate->rejectedLinks = std::move(selectedLinks->rejected);
    candidate->polygonRegions.assign(polyMesh->regs, polyMesh->regs + polyMesh->npolys);
    candidate->inspectionCells = std::move(inspectionCells);
    candidate->inspectionCellsTruncated = settings.maximumInspectionCells != 0
                                          && inspectionCount < spans;
    if (retainedBudget_) {
        const std::size_t bytes = sizeof(Implementation) + candidate->mesh->retainedBytes()
                                  + candidate->query->retainedBytes()
                                  + candidate->rejectedLinks.capacity() * sizeof(GroundDebugLink)
                                  + candidate->polygonRegions.capacity() * sizeof(std::uint16_t)
                                  + candidate->inspectionCells.capacity() * sizeof(Aabb);
        auto reservation = retainedBudget_->reserve(bytes);
        if (!reservation)
            return fail(GroundBuildStatus::budgetExceeded,
                        "Ground retained-payload budget exceeded during baked-mesh admission");
        candidate->retainedReservation = std::move(*reservation);
    }
    const GroundField resultField = candidate->field;
    implementation_ = std::move(candidate);
    return {GroundBuildStatus::success, resultField, {}};
}

} // namespace beyond_the_stars
