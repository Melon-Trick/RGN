#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>

#include <algorithm>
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

struct GeneratedGroundLinks {
    std::vector<float> vertices;
    std::vector<float> radii;
    std::vector<unsigned short> flags;
    std::vector<unsigned char> areas;
    std::vector<unsigned char> directions;
    std::vector<unsigned int> identifiers;

    [[nodiscard]] std::size_t size() const noexcept {
        return radii.size();
    }
};

[[nodiscard]] bool hasHeadroom(const rcSpan& span, int requiredHeight) {
    return !span.next
           || static_cast<int>(span.next->smin) - static_cast<int>(span.smax) >= requiredHeight;
}

GeneratedGroundLinks generateJumpLinks(const rcHeightfield& heightfield,
                                       const rcConfig& config,
                                       const GroundBuildSettings& settings) {
    GeneratedGroundLinks links;
    if (settings.maximumGeneratedLinks == 0 || settings.maximumJumpRise <= settings.maximumClimb
        || settings.maximumJumpDistance < config.cs)
        return links;

    const int samplingStride = std::max(
        1,
        static_cast<int>(std::ceil(std::max(config.cs, settings.agentRadius * 2.0F) / config.cs)));
    const float attachmentRadius =
        std::min(settings.maximumJumpDistance,
                 std::max(settings.agentRadius + config.cs * 2.0F, config.cs * 2.0F));
    const float minimumRise = settings.maximumClimb + config.ch * 0.5F;
    const float maximumRise = settings.maximumJumpRise + config.ch * 0.5F;

    links.vertices.reserve(settings.maximumGeneratedLinks * 6U);
    links.radii.reserve(settings.maximumGeneratedLinks);
    links.flags.reserve(settings.maximumGeneratedLinks);
    links.areas.reserve(settings.maximumGeneratedLinks);
    links.directions.reserve(settings.maximumGeneratedLinks);
    links.identifiers.reserve(settings.maximumGeneratedLinks);
    std::uint64_t observedCandidates{};

    const auto append = [&](int x,
                            int z,
                            int neighbourX,
                            int neighbourZ,
                            const rcSpan& first,
                            const rcSpan& second) {
        const float firstHeight = heightfield.bmin[1] + static_cast<float>(first.smax) * config.ch;
        const float secondHeight =
            heightfield.bmin[1] + static_cast<float>(second.smax) * config.ch;
        const float rise = std::abs(secondHeight - firstHeight);
        if (rise <= minimumRise || rise > maximumRise)
            return;

        const float firstX = heightfield.bmin[0] + (static_cast<float>(x) + 0.5F) * config.cs;
        const float firstZ = heightfield.bmin[2] + (static_cast<float>(z) + 0.5F) * config.cs;
        const float secondX =
            heightfield.bmin[0] + (static_cast<float>(neighbourX) + 0.5F) * config.cs;
        const float secondZ =
            heightfield.bmin[2] + (static_cast<float>(neighbourZ) + 0.5F) * config.cs;
        const bool firstIsLower = firstHeight < secondHeight;
        const float lower[3]{firstIsLower ? firstX : secondX,
                             firstIsLower ? firstHeight : secondHeight,
                             firstIsLower ? firstZ : secondZ};
        const float upper[3]{firstIsLower ? secondX : firstX,
                             firstIsLower ? secondHeight : firstHeight,
                             firstIsLower ? secondZ : firstZ};

        ++observedCandidates;
        std::uint64_t sample = static_cast<std::uint64_t>(static_cast<unsigned int>(x));
        sample = (sample << 32U) ^ static_cast<unsigned int>(z);
        sample ^= static_cast<std::uint64_t>(first.smax) << 16U;
        sample ^= static_cast<std::uint64_t>(second.smax);
        sample ^= sample >> 30U;
        sample *= UINT64_C(0xbf58476d1ce4e5b9);
        sample ^= sample >> 27U;
        sample *= UINT64_C(0x94d049bb133111eb);
        sample ^= sample >> 31U;
        const std::size_t slot = links.size() < settings.maximumGeneratedLinks
                                     ? links.size()
                                     : static_cast<std::size_t>(sample % observedCandidates);
        if (slot >= settings.maximumGeneratedLinks)
            return;
        if (slot == links.size()) {
            links.vertices.resize(links.vertices.size() + 6U);
            links.radii.push_back(attachmentRadius);
            links.flags.push_back(1);
            links.areas.push_back(0);
            links.directions.push_back(1);
            links.identifiers.push_back(static_cast<unsigned int>(slot + 1U));
        }
        const std::size_t vertexOffset = slot * 6U;
        std::copy(
            lower, lower + 3, links.vertices.begin() + static_cast<std::ptrdiff_t>(vertexOffset));
        std::copy(upper,
                  upper + 3,
                  links.vertices.begin() + static_cast<std::ptrdiff_t>(vertexOffset + 3U));
    };

    for (int z = 0; z < heightfield.height; ++z) {
        for (int x = 0; x < heightfield.width; ++x) {
            for (int direction = 0; direction < 2; ++direction) {
                const int neighbourX = x + (direction == 0 ? 1 : 0);
                const int neighbourZ = z + (direction == 1 ? 1 : 0);
                if (neighbourX >= heightfield.width || neighbourZ >= heightfield.height)
                    continue;
                const int samplingCoordinate = direction == 0 ? z : x;
                if (samplingCoordinate % samplingStride != 0)
                    continue;
                const rcSpan* first = heightfield.spans[x + z * heightfield.width];
                const rcSpan* second =
                    heightfield.spans[neighbourX + neighbourZ * heightfield.width];
                for (const rcSpan* left = first; left; left = left->next) {
                    if (left->area == RC_NULL_AREA || !hasHeadroom(*left, config.walkableHeight))
                        continue;
                    for (const rcSpan* right = second; right; right = right->next) {
                        if (right->area == RC_NULL_AREA
                            || !hasHeadroom(*right, config.walkableHeight))
                            continue;
                        append(x, z, neighbourX, neighbourZ, *left, *right);
                    }
                }
            }
        }
    }
    return links;
}

GroundBuildResult fail(GroundBuildStatus status, std::string_view message) {
    return {status, {}, std::string(message)};
}

std::optional<GeometryData> collectGeometry(const GeometryProvider& geometry,
                                            const GroundBuildSettings& settings,
                                            GroundBuildResult& failure) {
    GeometryData data;
    bool exceeded{};
    geometry.forEachTriangle([&](const Triangle& triangle) {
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

bool gridWithinBudget(Aabb bounds, const GroundBuildSettings& settings, int& width, int& depth) {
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
    rcCalcGridSize(minimum, maximum, settings.cellSize, &width, &depth);
    return width > 0 && depth > 0;
}

struct HeightfieldDeleter {
    void operator()(rcHeightfield* value) const {
        rcFreeHeightField(value);
    }
};
struct CompactHeightfieldDeleter {
    void operator()(rcCompactHeightfield* value) const {
        rcFreeCompactHeightfield(value);
    }
};
struct ContourSetDeleter {
    void operator()(rcContourSet* value) const {
        rcFreeContourSet(value);
    }
};
struct PolyMeshDeleter {
    void operator()(rcPolyMesh* value) const {
        rcFreePolyMesh(value);
    }
};
struct PolyMeshDetailDeleter {
    void operator()(rcPolyMeshDetail* value) const {
        rcFreePolyMeshDetail(value);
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
           && std::isfinite(maximumEdgeLength) && maximumEdgeLength >= 0.0F
           && std::isfinite(maximumEdgeError) && maximumEdgeError >= 0.0F && minimumRegionSize >= 0
           && mergedRegionSize >= 0 && maximumVerticesPerPolygon >= 3
           && maximumVerticesPerPolygon <= DT_VERTS_PER_POLYGON
           && std::isfinite(detailSampleDistance) && detailSampleDistance >= 0.0F
           && std::isfinite(detailSampleMaximumError) && detailSampleMaximumError >= 0.0F
           && spanMergeThreshold >= 0 && maximumTriangles > 0 && maximumCellCount > 0
           && maximumPathPolygons > 0 && maximumStraightPathPoints > 1
           && maximumPathPolygons <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && maximumStraightPathPoints <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && maximumGeneratedLinks <= static_cast<std::size_t>(std::numeric_limits<int>::max());
}

struct GroundNavigationProvider::Implementation {
    Implementation() = default;
    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;

    ~Implementation() {
        if (query)
            dtFreeNavMeshQuery(query);
        if (mesh)
            dtFreeNavMesh(mesh);
    }
    dtNavMesh* mesh{};
    dtNavMeshQuery* query{};
    GroundField field{};
    GroundBuildSettings settings{};
};

GroundNavigationProvider::GroundNavigationProvider() = default;
GroundNavigationProvider::~GroundNavigationProvider() = default;
GroundNavigationProvider::GroundNavigationProvider(GroundNavigationProvider&&) noexcept = default;
GroundNavigationProvider&
GroundNavigationProvider::operator=(GroundNavigationProvider&&) noexcept = default;

GroundBuildResult GroundNavigationProvider::build(const GeometryProvider& geometry,
                                                  Aabb bounds,
                                                  const GroundBuildSettings& settings) {
    if (!bounds.valid() || bounds.size().x <= 0.0F || bounds.size().y <= 0.0F
        || bounds.size().z <= 0.0F || !settings.valid())
        return fail(GroundBuildStatus::invalidInput, "invalid ground build input");

    GroundBuildResult failure;
    auto geometryData = collectGeometry(geometry, settings, failure);
    if (!geometryData)
        return failure;
    int width{};
    int depth{};
    if (!gridWithinBudget(bounds, settings, width, depth))
        return fail(GroundBuildStatus::budgetExceeded, "ground grid exceeds explicit cell budget");

    rcConfig config{};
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

    rcContext context(false);
    std::unique_ptr<rcHeightfield, HeightfieldDeleter> heightfield(rcAllocHeightfield());
    if (!heightfield
        || !rcCreateHeightfield(&context,
                                *heightfield,
                                config.width,
                                config.height,
                                config.bmin,
                                config.bmax,
                                config.cs,
                                config.ch))
        return fail(GroundBuildStatus::allocationFailure, "ground heightfield allocation failed");

    const int triangleCount = static_cast<int>(geometryData->indices.size() / 3U);
    std::vector<unsigned char> areas(static_cast<std::size_t>(triangleCount), RC_NULL_AREA);
    rcMarkWalkableTriangles(&context,
                            config.walkableSlopeAngle,
                            geometryData->vertices.data(),
                            static_cast<int>(geometryData->vertices.size() / 3U),
                            geometryData->indices.data(),
                            triangleCount,
                            areas.data());
    if (!rcRasterizeTriangles(&context,
                              geometryData->vertices.data(),
                              static_cast<int>(geometryData->vertices.size() / 3U),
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
        for (rcSpan* span = heightfield->spans[index]; span; span = span->next)
            ++spans;
    const std::size_t walkable =
        static_cast<std::size_t>(std::count(areas.begin(), areas.end(), RC_WALKABLE_AREA));

    GeneratedGroundLinks generatedLinks = generateJumpLinks(*heightfield, config, settings);

    rcFilterLowHangingWalkableObstacles(&context, config.walkableClimb, *heightfield);
    rcFilterLedgeSpans(&context, config.walkableHeight, config.walkableClimb, *heightfield);
    rcFilterWalkableLowHeightSpans(&context, config.walkableHeight, *heightfield);

    std::unique_ptr<rcCompactHeightfield, CompactHeightfieldDeleter> compact(
        rcAllocCompactHeightfield());
    if (!compact
        || !rcBuildCompactHeightfield(
            &context, config.walkableHeight, config.walkableClimb, *heightfield, *compact))
        return fail(GroundBuildStatus::allocationFailure,
                    "ground compact heightfield build failed");
    heightfield.reset();
    if ((config.walkableRadius > 0
         && !rcErodeWalkableArea(&context, config.walkableRadius, *compact))
        || !rcBuildDistanceField(&context, *compact)
        || !rcBuildRegions(&context, *compact, 0, config.minRegionArea, config.mergeRegionArea))
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground walkable-region build failed");

    std::unique_ptr<rcContourSet, ContourSetDeleter> contours(rcAllocContourSet());
    if (!contours
        || !rcBuildContours(
            &context, *compact, config.maxSimplificationError, config.maxEdgeLen, *contours))
        return fail(GroundBuildStatus::navigationMeshFailure, "ground contour build failed");
    std::unique_ptr<rcPolyMesh, PolyMeshDeleter> polyMesh(rcAllocPolyMesh());
    if (!polyMesh || !rcBuildPolyMesh(&context, *contours, config.maxVertsPerPoly, *polyMesh))
        return fail(GroundBuildStatus::navigationMeshFailure, "ground polygon mesh build failed");
    std::unique_ptr<rcPolyMeshDetail, PolyMeshDetailDeleter> detail(rcAllocPolyMeshDetail());
    if (!detail
        || !rcBuildPolyMeshDetail(&context,
                                  *polyMesh,
                                  *compact,
                                  config.detailSampleDist,
                                  config.detailSampleMaxError,
                                  *detail))
        return fail(GroundBuildStatus::navigationMeshFailure, "ground detail mesh build failed");

    for (int index = 0; index < polyMesh->npolys; ++index) {
        if (polyMesh->areas[index] == RC_WALKABLE_AREA)
            polyMesh->areas[index] = 0;
        if (polyMesh->areas[index] == 0)
            polyMesh->flags[index] = 1;
    }
    dtNavMeshCreateParams parameters{};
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
    parameters.offMeshConVerts = generatedLinks.vertices.data();
    parameters.offMeshConRad = generatedLinks.radii.data();
    parameters.offMeshConFlags = generatedLinks.flags.data();
    parameters.offMeshConAreas = generatedLinks.areas.data();
    parameters.offMeshConDir = generatedLinks.directions.data();
    parameters.offMeshConUserID = generatedLinks.identifiers.data();
    parameters.offMeshConCount = static_cast<int>(generatedLinks.size());
    parameters.walkableHeight = settings.agentHeight;
    parameters.walkableRadius = settings.agentRadius;
    parameters.walkableClimb = settings.maximumClimb;
    parameters.bmin[0] = polyMesh->bmin[0];
    parameters.bmin[1] = polyMesh->bmin[1];
    parameters.bmin[2] = polyMesh->bmin[2];
    parameters.bmax[0] = polyMesh->bmax[0];
    parameters.bmax[1] = polyMesh->bmax[1];
    parameters.bmax[2] = polyMesh->bmax[2];
    parameters.cs = config.cs;
    parameters.ch = config.ch;
    parameters.buildBvTree = true;

    unsigned char* navigationData{};
    int navigationDataSize{};
    if (!dtCreateNavMeshData(&parameters, &navigationData, &navigationDataSize))
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground navigation data build failed");

    auto candidate = std::make_unique<Implementation>();
    candidate->mesh = dtAllocNavMesh();
    if (!candidate->mesh) {
        dtFree(navigationData);
        return fail(GroundBuildStatus::allocationFailure,
                    "ground navigation mesh allocation failed");
    }
    if (dtStatusFailed(
            candidate->mesh->init(navigationData, navigationDataSize, DT_TILE_FREE_DATA))) {
        dtFree(navigationData);
        return fail(GroundBuildStatus::navigationMeshFailure,
                    "ground navigation mesh initialization failed");
    }
    candidate->query = dtAllocNavMeshQuery();
    const int queryNodes =
        static_cast<int>(std::min<std::size_t>(settings.maximumPathPolygons, 65'535));
    if (!candidate->query || dtStatusFailed(candidate->query->init(candidate->mesh, queryNodes)))
        return fail(GroundBuildStatus::allocationFailure, "ground query allocation failed");

    candidate->field = {bounds,
                        width,
                        depth,
                        static_cast<std::size_t>(triangleCount),
                        walkable,
                        spans,
                        static_cast<std::size_t>(polyMesh->npolys),
                        generatedLinks.size()};
    candidate->settings = settings;
    const GroundField resultField = candidate->field;
    implementation_ = std::move(candidate);
    return {GroundBuildStatus::success, resultField, {}};
}

bool GroundNavigationProvider::valid() const noexcept {
    return implementation_ && implementation_->mesh && implementation_->query;
}

PathResult
GroundNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!valid() || !start.finite() || !goal.finite() || !options.valid()
        || options.policies.queryFilter || options.policies.traversalCostCalculator)
        return {PathStatus::invalidRequest, {}, "invalid ground path request"};
    if (options.traversal.agentRadius > implementation_->settings.agentRadius)
        return {PathStatus::invalidRequest,
                {},
                "query agent radius exceeds the baked ground-navigation radius"};

    const float startPosition[3]{start.x, start.z, start.y};
    const float goalPosition[3]{goal.x, goal.z, goal.y};
    const float horizontalProjectionExtent =
        std::max({implementation_->settings.agentRadius * 4.0F,
                  implementation_->settings.cellSize * 8.0F,
                  implementation_->settings.maximumClimb * 2.0F});
    const float verticalProjectionExtent = std::max(implementation_->settings.agentHeight * 2.0F,
                                                    implementation_->settings.maximumClimb * 2.0F);
    const float extent[3]{
        horizontalProjectionExtent, verticalProjectionExtent, horizontalProjectionExtent};
    dtQueryFilter filter;
    filter.setIncludeFlags(1);
    filter.setExcludeFlags(0);
    dtPolyRef startReference{};
    dtPolyRef goalReference{};
    float nearestStart[3]{};
    float nearestGoal[3]{};
    if (dtStatusFailed(implementation_->query->findNearestPoly(
            startPosition, extent, &filter, &startReference, nearestStart))
        || startReference == 0)
        return {PathStatus::noPath, {}, "start is outside the ground navmesh projection range"};
    if (dtStatusFailed(implementation_->query->findNearestPoly(
            goalPosition, extent, &filter, &goalReference, nearestGoal))
        || goalReference == 0)
        return {PathStatus::noPath, {}, "goal is outside the ground navmesh projection range"};

    const std::size_t polygonBudget =
        std::min({implementation_->settings.maximumPathPolygons,
                  options.search.maximumExpandedNodes,
                  static_cast<std::size_t>(std::numeric_limits<int>::max())});
    std::vector<dtPolyRef> corridor(polygonBudget);
    int corridorCount{};
    const dtStatus corridorStatus =
        implementation_->query->findPath(startReference,
                                         goalReference,
                                         nearestStart,
                                         nearestGoal,
                                         &filter,
                                         corridor.data(),
                                         &corridorCount,
                                         static_cast<int>(corridor.size()));
    if (dtStatusFailed(corridorStatus) || corridorCount <= 0)
        return {PathStatus::noPath, {}, "ground query could not find a polygon corridor"};
    if (corridor[static_cast<std::size_t>(corridorCount - 1)] != goalReference) {
        if (dtStatusDetail(corridorStatus, DT_BUFFER_TOO_SMALL)
            || static_cast<std::size_t>(corridorCount) >= corridor.size())
            return {PathStatus::budgetExceeded, {}, "ground polygon budget exhausted"};
        return {PathStatus::noPath, {}, "ground polygon corridor does not reach the goal"};
    }

    const std::size_t straightBudget =
        std::min(implementation_->settings.maximumStraightPathPoints,
                 static_cast<std::size_t>(std::numeric_limits<int>::max()));
    std::vector<float> straight(straightBudget * 3U);
    std::vector<unsigned char> flags(straightBudget);
    std::vector<dtPolyRef> references(straightBudget);
    int straightCount{};
    const dtStatus straightStatus =
        implementation_->query->findStraightPath(nearestStart,
                                                 nearestGoal,
                                                 corridor.data(),
                                                 corridorCount,
                                                 straight.data(),
                                                 flags.data(),
                                                 references.data(),
                                                 &straightCount,
                                                 static_cast<int>(straightBudget),
                                                 DT_STRAIGHTPATH_ALL_CROSSINGS);
    if (dtStatusFailed(straightStatus))
        return {PathStatus::noPath, {}, "ground surface-path extraction failed"};
    if (dtStatusDetail(straightStatus, DT_BUFFER_TOO_SMALL))
        return {PathStatus::budgetExceeded, {}, "ground surface-path point budget exhausted"};
    if (straightCount <= 0)
        return {PathStatus::noPath, {}, "ground surface-path extraction produced no points"};

    Path path;
    path.expandedNodes = static_cast<std::size_t>(corridorCount);
    path.points.reserve(std::min(straightBudget, static_cast<std::size_t>(straightCount) * 4U));
    std::vector<dtPolyRef> pointReferences;
    pointReferences.reserve(path.points.capacity());
    path.points.push_back({{straight[0], straight[2], straight[1]}, 0, {}});
    pointReferences.push_back(startReference);
    float surfaceHeight = straight[1];
    const float projectionExtent[3]{implementation_->settings.cellSize * 2.0F,
                                    std::max(implementation_->settings.agentHeight,
                                             implementation_->settings.maximumClimb * 2.0F),
                                    implementation_->settings.cellSize * 2.0F};
    const float maximumHeightChange =
        implementation_->settings.maximumClimb + implementation_->settings.cellHeight * 2.0F;
    for (int segment = 1; segment < straightCount; ++segment) {
        const std::size_t fromOffset = static_cast<std::size_t>(segment - 1) * 3U;
        const std::size_t toOffset = static_cast<std::size_t>(segment) * 3U;
        if ((flags[static_cast<std::size_t>(segment - 1)] & DT_STRAIGHTPATH_OFFMESH_CONNECTION)
            != 0) {
            const Vec3 landing{straight[toOffset], straight[toOffset + 2], straight[toOffset + 1]};
            if (path.points.size() >= straightBudget)
                return {
                    PathStatus::budgetExceeded, {}, "ground surface-path point budget exhausted"};
            path.points.push_back({landing, 0, {}});
            const dtPolyRef landingReference = references[static_cast<std::size_t>(segment)] != 0
                                                   ? references[static_cast<std::size_t>(segment)]
                                                   : goalReference;
            pointReferences.push_back(landingReference);
            surfaceHeight = straight[toOffset + 1];
            continue;
        }
        const float differenceX = straight[toOffset] - straight[fromOffset];
        const float differenceZ = straight[toOffset + 2] - straight[fromOffset + 2];
        const float horizontalLength =
            std::sqrt(differenceX * differenceX + differenceZ * differenceZ);
        const int samples = std::max(
            1, static_cast<int>(std::ceil(horizontalLength / implementation_->settings.cellSize)));
        for (int sample = 1; sample <= samples; ++sample) {
            const float alpha = static_cast<float>(sample) / static_cast<float>(samples);
            float probe[3]{straight[fromOffset] + differenceX * alpha,
                           surfaceHeight,
                           straight[fromOffset + 2] + differenceZ * alpha};
            dtPolyRef surfaceReference{};
            float nearest[3]{};
            if (dtStatusFailed(implementation_->query->findNearestPoly(
                    probe, projectionExtent, &filter, &surfaceReference, nearest))
                || surfaceReference == 0)
                return {PathStatus::noPath,
                        {},
                        "ground surface projection failed inside the polygon corridor"};
            float projectedHeight{};
            const bool overSurface = dtStatusSucceed(
                implementation_->query->getPolyHeight(surfaceReference, probe, &projectedHeight));
            const float nextHeight = overSurface ? projectedHeight : nearest[1];
            if (std::abs(nextHeight - surfaceHeight) > maximumHeightChange)
                return {PathStatus::noPath,
                        {},
                        "ground surface path contains an unsupported vertical discontinuity"};
            surfaceHeight = nextHeight;
            const Vec3 position{overSurface ? probe[0] : nearest[0],
                                overSurface ? probe[2] : nearest[2],
                                surfaceHeight};
            if (distance(path.points.back().position, position)
                > implementation_->settings.cellSize * 0.1F) {
                if (path.points.size() >= straightBudget)
                    return {PathStatus::budgetExceeded,
                            {},
                            "ground surface-path point budget exhausted"};
                path.points.push_back({position, 0, {}});
                pointReferences.push_back(surfaceReference);
            }
        }
    }

    const float clearanceHorizon = std::max({options.traversal.preferredClearance,
                                             options.traversal.agentRadius * 4.0F,
                                             implementation_->settings.agentRadius * 4.0F,
                                             implementation_->settings.cellSize * 8.0F});
    path.minimumClearance = clearanceHorizon;
    path.corridor.reserve(path.points.size());
    for (std::size_t index = 0; index < path.points.size(); ++index) {
        PathPoint& point = path.points[index];
        const Vec3 previous = index == 0 ? point.position : path.points[index - 1].position;
        const Vec3 next =
            index + 1 == path.points.size() ? point.position : path.points[index + 1].position;
        const Vec3 incoming = (point.position - previous).normalized();
        const Vec3 outgoing = (next - point.position).normalized();
        point.direction = index + 1 < path.points.size() ? outgoing : incoming;
        point.facingDirection = point.direction;

        const float queryPosition[3]{point.position.x, point.position.z, point.position.y};
        float wallDistance = clearanceHorizon;
        float wallPosition[3]{};
        float wallNormal[3]{};
        if (dtStatusFailed(implementation_->query->findDistanceToWall(pointReferences[index],
                                                                      queryPosition,
                                                                      clearanceHorizon,
                                                                      &filter,
                                                                      &wallDistance,
                                                                      wallPosition,
                                                                      wallNormal)))
            wallDistance = 0.0F;
        point.clearance = std::max(0.0F, wallDistance);
        path.minimumClearance = std::min(path.minimumClearance, point.clearance);
        path.corridor.push_back({point.position,
                                 {},
                                 std::max(0.0F, point.clearance - options.traversal.agentRadius),
                                 {}});

        point.curvature = 0.0F;
        if (index > 0 && index + 1 < path.points.size()) {
            const float averageLength =
                0.5F * (distance(previous, point.position) + distance(point.position, next));
            if (averageLength > std::numeric_limits<float>::epsilon()) {
                const float cosine = std::clamp(dot(incoming, outgoing), -1.0F, 1.0F);
                point.curvature = std::acos(cosine) / averageLength;
            }
        }
        point.recommendedSpeed = options.trajectory.maximumSpeed;
        if (point.curvature > std::numeric_limits<float>::epsilon())
            point.recommendedSpeed = std::min(
                point.recommendedSpeed,
                std::sqrt(options.trajectory.maximumLateralAcceleration / point.curvature));
        if (options.traversal.preferredClearance > options.traversal.agentRadius) {
            const float desiredRoom =
                options.traversal.preferredClearance - options.traversal.agentRadius;
            const float availableRoom =
                std::max(0.0F, point.clearance - options.traversal.agentRadius);
            point.recommendedSpeed *= std::clamp(availableRoom / desiredRoom, 0.1F, 1.0F);
        }
    }
    path.length = pathLength(path);
    path.cost = path.length;
    return {PathStatus::success, std::move(path), {}};
}

const GroundField& GroundNavigationProvider::field() const noexcept {
    static const GroundField empty;
    return implementation_ ? implementation_->field : empty;
}

GroundBuildResult GroundNavigation::rasterize(const GeometryProvider& geometry,
                                              Aabb bounds,
                                              const GroundBuildSettings& settings) const {
    GroundNavigationProvider provider;
    return provider.build(geometry, bounds, settings);
}

} // namespace beyond_the_stars
