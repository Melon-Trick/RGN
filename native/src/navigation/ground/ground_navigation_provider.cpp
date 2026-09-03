#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_query_trace_scope.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ground_query.h>
#include <ground_query_mesh.h>
#include <ground_query_node.h>
#include <ground_query_status.h>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

[[nodiscard]] std::size_t estimatedSurfacePointCapacity(
    const std::vector<float>& straight,
    const std::vector<unsigned char>& flags,
    int straightCount,
    float cellSize,
    std::size_t maximumPoints) {
    std::size_t result = 1U;
    for (int segment = 1; segment < straightCount && result < maximumPoints; ++segment) {
        const std::size_t from = static_cast<std::size_t>(segment - 1) * 3U;
        const std::size_t to = static_cast<std::size_t>(segment) * 3U;
        const float differenceX = straight[to] - straight[from];
        const float differenceZ = straight[to + 2U] - straight[from + 2U];
        const float horizontalLength =
            std::sqrt(differenceX * differenceX + differenceZ * differenceZ);
        std::size_t additions = static_cast<std::size_t>(
            std::max(1, static_cast<int>(std::ceil(horizontalLength / cellSize))));
        if ((flags[static_cast<std::size_t>(segment - 1)]
             & BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION)
            != 0)
            additions += 2U;
        result += std::min(additions, maximumPoints - result);
    }
    return result;
}

} // namespace

GroundNavigationProvider::Implementation::~Implementation() {
    if (query)
        btsGroundQueryFreeNavMeshQuery(query);
    if (mesh)
        btsGroundQueryFreeNavMesh(mesh);
}

GroundNavigationProvider::GroundNavigationProvider() = default;
GroundNavigationProvider::~GroundNavigationProvider() = default;
GroundNavigationProvider::GroundNavigationProvider(GroundNavigationProvider&&) noexcept = default;
GroundNavigationProvider&
GroundNavigationProvider::operator=(GroundNavigationProvider&&) noexcept = default;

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

    Implementation::QueryTrace trace;
    trace.start = start;
    trace.goal = goal;
    const bool collectQueryTrace = ground::detail::groundQueryTraceCollectionEnabled();
    const auto commitTrace = [&](GroundDebugQueryState state) {
        if (!collectQueryTrace)
            return;
        trace.state = state;
        std::scoped_lock lock(implementation_->traceMutex);
        implementation_->lastTrace = trace;
    };
    const auto failExtraction = [&](GroundPathExtractionFailure failure,
                                    PathStatus status,
                                    const char* message) -> PathResult {
        trace.extractionFailure = failure;
        commitTrace(GroundDebugQueryState::pathExtractionFailed);
        return {status, {}, message};
    };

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
    btsGroundQueryQueryFilter filter;
    filter.setIncludeFlags(1);
    filter.setExcludeFlags(0);
    btsGroundQueryPolyRef startReference{};
    btsGroundQueryPolyRef goalReference{};
    float nearestStart[3]{};
    float nearestGoal[3]{};
    if (btsGroundQueryStatusFailed(implementation_->query->findNearestPoly(
            startPosition, extent, &filter, &startReference, nearestStart))
        || startReference == 0) {
        commitTrace(GroundDebugQueryState::startProjectionFailed);
        return {PathStatus::noPath, {}, "start is outside the ground navmesh projection range"};
    }
    trace.startReference = startReference;
    trace.projectedStart = {nearestStart[0], nearestStart[2], nearestStart[1]};
    trace.hasProjectedStart = true;
    if (btsGroundQueryStatusFailed(implementation_->query->findNearestPoly(
            goalPosition, extent, &filter, &goalReference, nearestGoal))
        || goalReference == 0) {
        commitTrace(GroundDebugQueryState::goalProjectionFailed);
        return {PathStatus::noPath, {}, "goal is outside the ground navmesh projection range"};
    }
    trace.goalReference = goalReference;
    trace.projectedGoal = {nearestGoal[0], nearestGoal[2], nearestGoal[1]};
    trace.hasProjectedGoal = true;

    const std::size_t polygonBudget =
        std::min({implementation_->settings.maximumPathPolygons,
                  options.search.maximumExpandedNodes,
                  static_cast<std::size_t>(std::numeric_limits<int>::max())});
    std::vector<btsGroundQueryPolyRef> corridor(polygonBudget);
    int corridorCount{};
    const btsGroundQueryStatus corridorStatus =
        implementation_->query->findPath(startReference,
                                         goalReference,
                                         nearestStart,
                                         nearestGoal,
                                         &filter,
                                         corridor.data(),
                                         &corridorCount,
                                         static_cast<int>(corridor.size()));
    const btsGroundQueryNodePool* exploredNodes = implementation_->query->getNodePool();
    if (collectQueryTrace && exploredNodes) {
        trace.explored.reserve(static_cast<std::size_t>(exploredNodes->getNodeCount()));
        for (int index = 1; index <= exploredNodes->getNodeCount(); ++index) {
            const btsGroundQueryNode* node =
                exploredNodes->getNodeAtIdx(static_cast<unsigned int>(index));
            if (node && (node->flags & BTS_GROUND_QUERY_NODE_CLOSED) != 0)
                trace.explored.push_back(node->id);
        }
    }
    if (collectQueryTrace && corridorCount > 0)
        trace.corridor.assign(corridor.begin(), corridor.begin() + corridorCount);
    if (btsGroundQueryStatusFailed(corridorStatus) || corridorCount <= 0) {
        commitTrace(GroundDebugQueryState::corridorFailed);
        return {PathStatus::noPath, {}, "ground query could not find a polygon corridor"};
    }
    const bool partialCorridor =
        corridor[static_cast<std::size_t>(corridorCount - 1)] != goalReference;
    if (partialCorridor && !options.search.allowPartial) {
        if (btsGroundQueryStatusDetail(corridorStatus, BTS_GROUND_QUERY_BUFFER_TOO_SMALL)
            || static_cast<std::size_t>(corridorCount) >= corridor.size()) {
            commitTrace(GroundDebugQueryState::budgetExceeded);
            return {PathStatus::budgetExceeded, {}, "ground polygon budget exhausted"};
        }
        commitTrace(GroundDebugQueryState::corridorPartial);
        return {PathStatus::noPath, {}, "ground polygon corridor does not reach the goal"};
    }
    const std::size_t straightBudget =
        std::min(implementation_->settings.maximumStraightPathPoints,
                 static_cast<std::size_t>(std::numeric_limits<int>::max()));
    std::vector<float> straight(straightBudget * 3U);
    std::vector<unsigned char> flags(straightBudget);
    std::vector<btsGroundQueryPolyRef> references(straightBudget);
    int straightCount{};
    const btsGroundQueryStatus straightStatus =
        implementation_->query->findStraightPath(nearestStart,
                                                 nearestGoal,
                                                 corridor.data(),
                                                 corridorCount,
                                                 straight.data(),
                                                 flags.data(),
                                                 references.data(),
                                                 &straightCount,
                                                 static_cast<int>(straightBudget),
                                                 BTS_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS);
    if (btsGroundQueryStatusFailed(straightStatus))
        return failExtraction(GroundPathExtractionFailure::straightPathQuery,
                              PathStatus::noPath,
                              "ground straight-path query failed");
    if (btsGroundQueryStatusDetail(straightStatus, BTS_GROUND_QUERY_PARTIAL_RESULT))
        return failExtraction(GroundPathExtractionFailure::straightPathPartial,
                              PathStatus::noPath,
                              "ground straight-path query returned a partial result");
    if (btsGroundQueryStatusDetail(straightStatus, BTS_GROUND_QUERY_BUFFER_TOO_SMALL))
        return failExtraction(GroundPathExtractionFailure::straightPathPointBudget,
                              PathStatus::budgetExceeded,
                              "ground straight-path point budget exhausted");
    if (straightCount <= 0)
        return failExtraction(GroundPathExtractionFailure::emptyStraightPath,
                              PathStatus::noPath,
                              "ground straight-path query produced no points");

    Path path;
    path.expandedNodes = static_cast<std::size_t>(corridorCount);
    path.points.reserve(estimatedSurfacePointCapacity(
        straight, flags, straightCount, implementation_->settings.cellSize, straightBudget));
    std::vector<btsGroundQueryPolyRef> pointReferences;
    pointReferences.reserve(path.points.capacity());
    path.points.push_back({{straight[0], straight[2], straight[1]}, 0, {}});
    pointReferences.push_back(startReference);
    float surfaceHeight = straight[1];
    const float maximumHeightChange =
        implementation_->settings.maximumClimb + implementation_->settings.cellHeight * 2.0F;
    std::size_t corridorCursor{};
    for (int segment = 1; segment < straightCount; ++segment) {
        const std::size_t fromOffset = static_cast<std::size_t>(segment - 1) * 3U;
        const std::size_t toOffset = static_cast<std::size_t>(segment) * 3U;
        float segmentStart[3]{
            straight[fromOffset], straight[fromOffset + 1], straight[fromOffset + 2]};
        btsGroundQueryPolyRef segmentReference = references[static_cast<std::size_t>(segment - 1)];
        if ((flags[static_cast<std::size_t>(segment - 1)]
             & BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION)
            != 0) {
            const btsGroundQueryPolyRef connectionReference = segmentReference;
            const auto searchBegin =
                corridor.begin()
                + static_cast<std::ptrdiff_t>(std::min(corridorCursor, corridor.size()));
            const auto connection = std::find(searchBegin, corridor.end(), connectionReference);
            if (connectionReference == 0 || connection == corridor.end()
                || connection == corridor.begin())
                return failExtraction(
                    GroundPathExtractionFailure::unresolvedOffMeshConnection,
                    PathStatus::noPath,
                    "ground straight path contains an unresolved off-mesh connection");

            const btsGroundQueryPolyRef previousReference = *(connection - 1);
            float takeoffPosition[3]{};
            float landingPosition[3]{};
            if (btsGroundQueryStatusFailed(implementation_->mesh->getOffMeshConnectionPolyEndPoints(
                    previousReference, connectionReference, takeoffPosition, landingPosition)))
                return failExtraction(GroundPathExtractionFailure::offMeshEndpointExtraction,
                                      PathStatus::noPath,
                                      "ground off-mesh connection endpoint extraction failed");

            const float horizontalX = landingPosition[0] - takeoffPosition[0];
            const float horizontalZ = landingPosition[2] - takeoffPosition[2];
            const float horizontalDistance =
                std::sqrt(horizontalX * horizontalX + horizontalZ * horizontalZ);
            const float heightChange = landingPosition[1] - takeoffPosition[1];
            const float verticalDistance = std::abs(heightChange);
            const float maximumHorizontalDistance = std::max(
                implementation_->settings.maximumJumpDistance, implementation_->settings.cellSize);
            const float maximumVerticalDistance =
                heightChange < 0.0F ? implementation_->settings.maximumFallDistance
                                    : implementation_->settings.maximumJumpRise;
            if (horizontalDistance > maximumHorizontalDistance + implementation_->settings.cellSize
                || verticalDistance
                       > maximumVerticalDistance + implementation_->settings.cellHeight)
                return failExtraction(
                    GroundPathExtractionFailure::traversalEnvelope,
                    PathStatus::noPath,
                    "ground off-mesh connection exceeds the configured traversal envelope");

            const Vec3 takeoff{takeoffPosition[0], takeoffPosition[2], takeoffPosition[1]};
            if (distance(path.points.back().position, takeoff)
                > implementation_->settings.cellSize * 0.1F) {
                if (path.points.size() >= straightBudget)
                    return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                          PathStatus::budgetExceeded,
                                          "ground surface-path point budget exhausted");
                path.points.push_back({takeoff, 0, {}});
                pointReferences.push_back(previousReference);
            }

            const auto landingPolygon = connection + 1;
            const btsGroundQueryPolyRef landingReference =
                landingPolygon != corridor.end() ? *landingPolygon : goalReference;
            segmentReference = landingReference;
            const Vec3 landing{landingPosition[0], landingPosition[2], landingPosition[1]};
            if (distance(path.points.back().position, landing)
                > implementation_->settings.cellSize * 0.1F) {
                if (path.points.size() >= straightBudget)
                    return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                          PathStatus::budgetExceeded,
                                          "ground surface-path point budget exhausted");
                path.points.push_back({landing, 0, {}});
                pointReferences.push_back(landingReference);
            }
            surfaceHeight = landingPosition[1];
            std::copy(landingPosition, landingPosition + 3, segmentStart);
            corridorCursor =
                static_cast<std::size_t>(std::distance(corridor.begin(), connection)) + 1U;
        }
        const float differenceX = straight[toOffset] - segmentStart[0];
        const float differenceZ = straight[toOffset + 2] - segmentStart[2];
        const float horizontalLength =
            std::sqrt(differenceX * differenceX + differenceZ * differenceZ);
        const int samples = std::max(
            1, static_cast<int>(std::ceil(horizontalLength / implementation_->settings.cellSize)));
        for (int sample = 1; sample <= samples; ++sample) {
            const float alpha = static_cast<float>(sample) / static_cast<float>(samples);
            float probe[3]{segmentStart[0] + differenceX * alpha,
                           surfaceHeight,
                           segmentStart[2] + differenceZ * alpha};
            float projected[3]{};
            float nextHeight{};
            Vec3 position;
            if (segmentReference != 0
                && btsGroundQueryStatusSucceed(
                    implementation_->query->getPolyHeight(segmentReference, probe, &nextHeight))) {
                position = {probe[0], probe[2], nextHeight};
            } else {
                bool overSurface{};
                if (segmentReference == 0
                    || btsGroundQueryStatusFailed(implementation_->query->closestPointOnPoly(
                        segmentReference, probe, projected, &overSurface)))
                    return failExtraction(
                        GroundPathExtractionFailure::surfaceProjection,
                        PathStatus::noPath,
                        "ground surface projection failed inside the polygon corridor");
                nextHeight = projected[1];
                position = {overSurface ? probe[0] : projected[0],
                            overSurface ? probe[2] : projected[2],
                            nextHeight};
            }
            if (std::abs(nextHeight - surfaceHeight) > maximumHeightChange)
                return failExtraction(
                    GroundPathExtractionFailure::verticalDiscontinuity,
                    PathStatus::noPath,
                    "ground surface path contains an unsupported vertical discontinuity");
            surfaceHeight = nextHeight;
            if (distance(path.points.back().position, position)
                > implementation_->settings.cellSize * 0.1F) {
                if (path.points.size() >= straightBudget)
                    return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                          PathStatus::budgetExceeded,
                                          "ground surface-path point budget exhausted");
                path.points.push_back({position, 0, {}});
                pointReferences.push_back(segmentReference);
            }
        }
    }

    const float clearanceHorizon = std::max({options.traversal.preferredClearance,
                                             options.traversal.agentRadius * 4.0F,
                                             implementation_->settings.agentRadius * 4.0F,
                                             implementation_->settings.cellSize * 8.0F});
    const float automaticClearanceSpacing = std::max(implementation_->settings.agentRadius * 4.0F,
                                                     implementation_->settings.cellSize * 4.0F);
    const float requestedClearanceSpacing =
        options.postProcessing.corridorSampleSpacing > 0.0F
            ? options.postProcessing.corridorSampleSpacing
            : automaticClearanceSpacing;
    const float clearanceSpacing = std::clamp(requestedClearanceSpacing,
                                              implementation_->settings.cellSize,
                                              clearanceHorizon);
    std::vector<float> accumulatedDistances(path.points.size());
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        accumulatedDistances[index] = accumulatedDistances[index - 1]
                                      + distance(path.points[index - 1].position,
                                                 path.points[index].position);
    }
    std::vector<std::size_t> clearanceSamples{0};
    for (std::size_t index = 1; index + 1 < path.points.size(); ++index) {
        if (accumulatedDistances[index]
                - accumulatedDistances[clearanceSamples.back()]
            >= clearanceSpacing)
            clearanceSamples.push_back(index);
    }
    if (path.points.size() > 1 && clearanceSamples.back() != path.points.size() - 1)
        clearanceSamples.push_back(path.points.size() - 1);
    std::vector<float> sampledClearances(clearanceSamples.size(), clearanceHorizon);
    for (std::size_t sample = 0; sample < clearanceSamples.size(); ++sample) {
        const std::size_t pointIndex = clearanceSamples[sample];
        const Vec3 position = path.points[pointIndex].position;
        const float queryPosition[3]{position.x, position.z, position.y};
        float wallPosition[3]{};
        float wallNormal[3]{};
        if (btsGroundQueryStatusFailed(
                implementation_->query->findDistanceToWall(pointReferences[pointIndex],
                                                           queryPosition,
                                                           clearanceHorizon,
                                                           &filter,
                                                           &sampledClearances[sample],
                                                           wallPosition,
                                                           wallNormal)))
            sampledClearances[sample] = 0.0F;
    }

    path.minimumClearance = clearanceHorizon;
    path.corridor.reserve(path.points.size());
    std::size_t nextClearanceSample = clearanceSamples.size() > 1 ? 1 : 0;
    for (std::size_t index = 0; index < path.points.size(); ++index) {
        PathPoint& point = path.points[index];
        const Vec3 previous = index == 0 ? point.position : path.points[index - 1].position;
        const Vec3 next =
            index + 1 == path.points.size() ? point.position : path.points[index + 1].position;
        const Vec3 incoming = (point.position - previous).normalized();
        const Vec3 outgoing = (next - point.position).normalized();
        point.direction = index + 1 < path.points.size() ? outgoing : incoming;
        point.facingDirection = point.direction;

        while (nextClearanceSample + 1 < clearanceSamples.size()
               && clearanceSamples[nextClearanceSample] < index)
            ++nextClearanceSample;
        const std::size_t previousClearanceSample = nextClearanceSample == 0
                                                        ? 0
                                                        : nextClearanceSample - 1;
        const float previousLowerBound =
            sampledClearances[previousClearanceSample]
            - (accumulatedDistances[index]
               - accumulatedDistances[clearanceSamples[previousClearanceSample]]);
        const float nextLowerBound =
            sampledClearances[nextClearanceSample]
            - (accumulatedDistances[clearanceSamples[nextClearanceSample]]
               - accumulatedDistances[index]);
        point.clearance = std::max(
            {implementation_->settings.agentRadius, previousLowerBound, nextLowerBound});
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
    commitTrace(partialCorridor ? GroundDebugQueryState::corridorPartial
                                : GroundDebugQueryState::success);
    return {partialCorridor ? PathStatus::partial : PathStatus::success,
            std::move(path),
            partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
}

GroundDebugSnapshot GroundNavigationProvider::debugSnapshot() const {
    GroundDebugSnapshot snapshot;
    if (!valid())
        return snapshot;

    Implementation::QueryTrace trace;
    {
        std::scoped_lock lock(implementation_->traceMutex);
        trace = implementation_->lastTrace;
    }
    snapshot.queryState = trace.state;
    snapshot.extractionFailure = trace.extractionFailure;
    snapshot.queryStart = trace.start;
    snapshot.queryGoal = trace.goal;
    snapshot.projectedStart = trace.projectedStart;
    snapshot.projectedGoal = trace.projectedGoal;
    snapshot.hasProjectedStart = trace.hasProjectedStart;
    snapshot.hasProjectedGoal = trace.hasProjectedGoal;
    snapshot.corridorPolygonCount = trace.corridor.size();

    const std::unordered_set<btsGroundQueryPolyRef> corridor(trace.corridor.begin(),
                                                             trace.corridor.end());
    const std::unordered_set<btsGroundQueryPolyRef> explored(trace.explored.begin(),
                                                             trace.explored.end());
    const btsGroundQueryPolyRef frontierReference =
        trace.corridor.empty() ? 0 : trace.corridor.back();
    const btsGroundQueryNavMesh* navigationMesh = implementation_->mesh;
    for (int tileIndex = 0; tileIndex < navigationMesh->getMaxTiles(); ++tileIndex) {
        const btsGroundQueryMeshTile* tile = navigationMesh->getTile(tileIndex);
        if (!tile || !tile->header)
            continue;
        GroundDebugTile debugTile;
        debugTile.bounds = {{tile->header->bmin[0], tile->header->bmin[2], tile->header->bmin[1]},
                            {tile->header->bmax[0], tile->header->bmax[2], tile->header->bmax[1]}};
        debugTile.gridX = tile->header->x;
        debugTile.gridY = tile->header->y;
        debugTile.layer = tile->header->layer;
        debugTile.firstPolygon = snapshot.polygons.size();

        const btsGroundQueryPolyRef base = navigationMesh->getPolyRefBase(tile);
        const int groundPolygonCount = std::min(tile->header->polyCount, tile->header->offMeshBase);
        for (int polygonIndex = 0; polygonIndex < groundPolygonCount; ++polygonIndex) {
            const btsGroundQueryPoly& polygon = tile->polys[polygonIndex];
            if (polygon.getType() != BTS_GROUND_QUERY_POLYTYPE_GROUND)
                continue;
            GroundDebugPolygon debugPolygon;
            debugPolygon.vertexCount = polygon.vertCount;
            debugPolygon.reference =
                static_cast<std::uint64_t>(base | static_cast<btsGroundQueryPolyRef>(polygonIndex));
            debugPolygon.area = polygon.getArea();
            const btsGroundQueryPolyRef reference =
                static_cast<btsGroundQueryPolyRef>(debugPolygon.reference);
            debugPolygon.explored = explored.contains(reference);
            debugPolygon.corridor = corridor.contains(reference);
            debugPolygon.start = reference == trace.startReference;
            debugPolygon.goal = reference == trace.goalReference;
            debugPolygon.frontier =
                reference == frontierReference && trace.state != GroundDebugQueryState::success;
            for (std::size_t vertexIndex = 0; vertexIndex < debugPolygon.vertexCount;
                 ++vertexIndex) {
                const std::size_t offset =
                    static_cast<std::size_t>(polygon.verts[vertexIndex]) * 3U;
                debugPolygon.vertices[vertexIndex] = {
                    tile->verts[offset], tile->verts[offset + 2U], tile->verts[offset + 1U]};
            }
            snapshot.polygons.push_back(debugPolygon);
        }
        debugTile.polygonCount = snapshot.polygons.size() - debugTile.firstPolygon;
        snapshot.tiles.push_back(debugTile);

        for (int linkIndex = 0; linkIndex < tile->header->offMeshConCount; ++linkIndex) {
            const btsGroundQueryOffMeshConnection& link = tile->offMeshCons[linkIndex];
            const btsGroundQueryPolyRef reference =
                base | static_cast<btsGroundQueryPolyRef>(link.poly);
            bool startAttached = false;
            bool endAttached = false;
            const btsGroundQueryPoly& linkPolygon = tile->polys[link.poly];
            for (unsigned int queryLinkIndex = linkPolygon.firstLink;
                 queryLinkIndex != BTS_GROUND_QUERY_NULL_LINK
                 && queryLinkIndex < static_cast<unsigned int>(tile->header->maxLinkCount);) {
                const btsGroundQueryLink& queryLink = tile->links[queryLinkIndex];
                if (queryLink.ref != 0) {
                    startAttached = startAttached || queryLink.edge == 0;
                    endAttached = endAttached || queryLink.edge == 1;
                }
                queryLinkIndex = queryLink.next;
            }
            snapshot.links.push_back({{link.pos[0], link.pos[2], link.pos[1]},
                                      {link.pos[3], link.pos[5], link.pos[4]},
                                      link.rad,
                                      link.userId,
                                      (link.flags & BTS_GROUND_QUERY_OFFMESH_CON_BIDIR) != 0,
                                      corridor.contains(reference),
                                      startAttached,
                                      endAttached});
        }
    }
    snapshot.links.insert(snapshot.links.end(),
                          implementation_->rejectedLinks.begin(),
                          implementation_->rejectedLinks.end());
    return snapshot;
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
