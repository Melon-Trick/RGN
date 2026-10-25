#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_corridor_capture.h>
#include <rgn/navigation/ground/ground_corridor_materialization.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/ground_surface_capacity.h>
#include <rgn/navigation/ground/traversal/ground_traversal_envelope.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/path_point_geometry.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <ground_query.h>
#include <ground_query_mesh.h>
#include <ground_query_status.h>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn::ground::detail {
namespace {

bool roundSurfacePoint(const rgnGroundQueryNavMesh& mesh,
                       rgnGroundQueryPolyRef reference,
                       Vec3& point) {
    float coordinates[]{point.x, point.z, point.y};
    if (!mesh.roundSurfacePoint(reference, coordinates))
        return false;
    point = {coordinates[0], coordinates[2], coordinates[1]};
    return true;
}

// Interior spacing may decimate samples, never the funnel's mandatory corners
// or terminal point. Only an exactly identical anchor can share its predecessor.
// This decision takes O(1) time/state, with no allocation or callback. The caller
// still admits every emitted point against the existing output budget; preserving
// a required anchor can therefore produce an explicit budget refusal.
bool retainSurfaceSample(Vec3 previous, Vec3 position, bool anchor, float interiorSpacing) {
    return previous != position && (anchor || distance(previous, position) > interiorSpacing);
}

} // namespace

PathResult materializeCorridor(const CorridorQuery& request,
                               PathEstimate* estimate,
                               GroundPathExtractionFailure& failure) {
    failure = GroundPathExtractionFailure::none;
    const auto failExtraction = [&](GroundPathExtractionFailure reason,
                                    PathStatus status,
                                    const char* message) -> PathResult {
        failure = reason;
        return {status, {}, message};
    };
    if (request.corridor.empty())
        return {PathStatus::invalidRequest, {}, "empty ground materialization corridor"};
    const bool materialize = estimate == nullptr;
    const auto& options = request.options;
    auto* query = &request.query;
    const auto& filter = request.filter;
    const auto corridor = request.corridor;
    const int corridorCount = static_cast<int>(corridor.size());
    const auto startReference = request.startReference, goalReference = request.goalReference;
    const auto* nearestStart = request.start.data();
    const auto* nearestGoal = request.goal.data();
    const bool partialCorridor = request.partial;
    const std::size_t straightBudget =
        std::min(request.settings.maximumStraightPathPoints,
                 static_cast<std::size_t>(std::numeric_limits<int>::max()));
    auto straightStorage = std::make_unique_for_overwrite<float[]>(straightBudget * 3U);
    auto flagsStorage = std::make_unique_for_overwrite<unsigned char[]>(straightBudget);
    auto referencesStorage =
        std::make_unique_for_overwrite<rgnGroundQueryPolyRef[]>(straightBudget);
    std::span straight(straightStorage.get(), straightBudget * 3U);
    std::span flags(flagsStorage.get(), straightBudget);
    std::span references(referencesStorage.get(), straightBudget);
    int straightCount{};
    const rgnGroundQueryStatus straightStatus =
        query->findStraightPath(nearestStart,
                                nearestGoal,
                                corridor.data(),
                                corridorCount,
                                straight.data(),
                                flags.data(),
                                references.data(),
                                &straightCount,
                                static_cast<int>(straightBudget),
                                RGN_GROUND_QUERY_STRAIGHTPATH_ALL_CROSSINGS);
    if (rgnGroundQueryStatusFailed(straightStatus))
        return failExtraction(GroundPathExtractionFailure::straightPathQuery,
                              PathStatus::noPath,
                              "ground straight-path query failed");
    if (rgnGroundQueryStatusDetail(straightStatus, RGN_GROUND_QUERY_PARTIAL_RESULT))
        return failExtraction(GroundPathExtractionFailure::straightPathPartial,
                              PathStatus::noPath,
                              "ground straight-path query returned a partial result");
    if (rgnGroundQueryStatusDetail(straightStatus, RGN_GROUND_QUERY_BUFFER_TOO_SMALL))
        return failExtraction(GroundPathExtractionFailure::straightPathPointBudget,
                              PathStatus::budgetExceeded,
                              "ground straight-path point budget exhausted");
    if (straightCount <= 0)
        return failExtraction(GroundPathExtractionFailure::emptyStraightPath,
                              PathStatus::noPath,
                              "ground straight-path query produced no points");

    // The funnel clamps boundary endpoints using simplified polygon edges. Their height can
    // differ from the detailed walkable surface, even after findNearestPoly projected correctly.
    // Restore the detailed origin before estimating or sampling: otherwise the first sample
    // invents a vertical step. This is one bounded polygon projection, not a relaxed climb limit.
    float surfaceStart[3]{};
    if (rgnGroundQueryStatusFailed(
            query->closestPointOnPoly(startReference, straight.data(), surfaceStart, nullptr)))
        return failExtraction(GroundPathExtractionFailure::surfaceProjection,
                              PathStatus::noPath,
                              "ground surface projection failed at the path origin");
    Vec3 origin{surfaceStart[0], surfaceStart[2], surfaceStart[1]};
    if (!roundSurfacePoint(request.mesh, startReference, origin))
        return failExtraction(GroundPathExtractionFailure::surfaceProjection,
                              PathStatus::noPath,
                              "ground path origin is outside its detailed polygon");
    surfaceStart[0] = origin.x;
    surfaceStart[1] = origin.z;
    surfaceStart[2] = origin.y;
    std::copy(surfaceStart, surfaceStart + 3, straight.begin());

    const bool containsTraversalLink =
        std::ranges::any_of(flags.begin(), flags.begin() + straightCount, [](unsigned char flag) {
            return (flag & RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;
        });
    if (!materialize && !containsTraversalLink) {
        // Preserve the exact deduplication and accumulation order of pathLength, but
        // keep only the endpoint and cost consumed by the planner. No PathPoint payload
        // or heap-backed point list is needed for a candidate without traversal links.
        Vec3 endpoint{straight[0], straight[2], straight[1]};
        float length{};
        for (int index = 1; index < straightCount; ++index) {
            const std::size_t offset = static_cast<std::size_t>(index) * 3U;
            const Vec3 position{straight[offset], straight[offset + 2U], straight[offset + 1U]};
            if (distanceSquared(endpoint, position) > 1.0e-8F) {
                length += distance(endpoint, position);
                endpoint = position;
            }
        }
        estimate->endpoint = endpoint;
        estimate->cost = request.preferredCost.value_or(length);
        return {partialCorridor ? PathStatus::partial : PathStatus::success,
                {},
                partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
    }

    Path path;
    path.expandedNodes = static_cast<std::size_t>(corridorCount);
    path.points.reserve(ground::detail::estimatedSurfacePointCapacity(
        straight, flags, straightCount, request.settings.cellSize, straightBudget));
    std::vector<rgnGroundQueryPolyRef> pointReferences;
    pointReferences.reserve(path.points.capacity());
    path.points.push_back({{straight[0], straight[2], straight[1]}, 0, {}});
    pointReferences.push_back(startReference);
    float surfaceHeight = straight[1];
    const float maximumHeightChange =
        request.settings.maximumClimb + request.settings.cellHeight * 2.0F;
    std::size_t corridorCursor{};
    for (int segment = 1; segment < straightCount; ++segment) {
        const std::size_t fromOffset = static_cast<std::size_t>(segment - 1) * 3U;
        const std::size_t toOffset = static_cast<std::size_t>(segment) * 3U;
        float segmentStart[3]{
            straight[fromOffset], straight[fromOffset + 1], straight[fromOffset + 2]};
        rgnGroundQueryPolyRef segmentReference = references[static_cast<std::size_t>(segment - 1)];
        if ((flags[static_cast<std::size_t>(segment - 1)]
             & RGN_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION)
            != 0) {
            const rgnGroundQueryPolyRef connectionReference = segmentReference;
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

            const rgnGroundQueryPolyRef previousReference = *(connection - 1);
            float takeoffPosition[3]{};
            float landingPosition[3]{};
            if (rgnGroundQueryStatusFailed(request.mesh.getOffMeshConnectionPolyEndPoints(
                    previousReference, connectionReference, takeoffPosition, landingPosition)))
                return failExtraction(GroundPathExtractionFailure::offMeshEndpointExtraction,
                                      PathStatus::noPath,
                                      "ground off-mesh connection endpoint extraction failed");

            if (!ground::withinTraversalEnvelope(
                    takeoffPosition, landingPosition, request.settings))
                return failExtraction(
                    GroundPathExtractionFailure::traversalEnvelope,
                    PathStatus::noPath,
                    "ground off-mesh connection exceeds the configured traversal envelope");

            const Vec3 takeoff{takeoffPosition[0], takeoffPosition[2], takeoffPosition[1]};
            // Keep the exact ordered link endpoint, even when a nearby surface sample exists.
            // A geometric deduplication epsilon must not move a physical action's takeoff.
            if (path.points.back().position != takeoff) {
                if (path.points.size() >= straightBudget)
                    return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                          PathStatus::budgetExceeded,
                                          "ground surface-path point budget exhausted");
                path.points.push_back({takeoff, 0, {}});
                pointReferences.push_back(previousReference);
            }
            const std::size_t takeoffPoint = path.points.size() - 1;

            const auto landingPolygon = connection + 1;
            const rgnGroundQueryPolyRef landingReference =
                landingPolygon != corridor.end() ? *landingPolygon : goalReference;
            segmentReference = landingReference;
            const Vec3 landing{landingPosition[0], landingPosition[2], landingPosition[1]};
            if (path.points.size() >= straightBudget)
                return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                      PathStatus::budgetExceeded,
                                      "ground surface-path point budget exhausted");
            path.points.push_back({landing, 0, {}});
            pointReferences.push_back(landingReference);
            path.discontinuities.push_back(
                {request.source, connectionReference, takeoffPoint, path.points.size() - 1});
            surfaceHeight = landingPosition[1];
            std::copy(landingPosition, landingPosition + 3, segmentStart);
            corridorCursor =
                static_cast<std::size_t>(std::distance(corridor.begin(), connection)) + 1U;
        }
        const float differenceX = straight[toOffset] - segmentStart[0];
        const float differenceZ = straight[toOffset + 2] - segmentStart[2];
        const float horizontalLength =
            std::sqrt(differenceX * differenceX + differenceZ * differenceZ);
        const int samples =
            std::max(1, static_cast<int>(std::ceil(horizontalLength / request.settings.cellSize)));
        for (int sample = 1; sample <= samples; ++sample) {
            const float alpha = static_cast<float>(sample) / static_cast<float>(samples);
            // Preserve funnel corners exactly: a rounded a + (b - a) can miss a shared
            // portal vertex, leaving the next chord outside both incident polygons.
            float probe[3]{std::lerp(segmentStart[0], straight[toOffset], alpha),
                           surfaceHeight,
                           std::lerp(segmentStart[2], straight[toOffset + 2], alpha)};
            float projected[3]{};
            float nextHeight{};
            Vec3 position;
            if (segmentReference != 0
                && rgnGroundQueryStatusSucceed(
                    query->getPolyHeight(segmentReference, probe, &nextHeight))) {
                position = {probe[0], probe[2], nextHeight};
            } else {
                bool overSurface{};
                if (segmentReference == 0
                    || rgnGroundQueryStatusFailed(query->closestPointOnPoly(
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
            if (!roundSurfacePoint(request.mesh, segmentReference, position))
                return failExtraction(GroundPathExtractionFailure::surfaceProjection,
                                      PathStatus::noPath,
                                      "ground surface sample is outside its detailed polygon");
            nextHeight = position.z;
            if (std::abs(nextHeight - surfaceHeight) > maximumHeightChange)
                return failExtraction(
                    GroundPathExtractionFailure::verticalDiscontinuity,
                    PathStatus::noPath,
                    "ground surface path contains an unsupported vertical discontinuity");
            surfaceHeight = nextHeight;
            if (retainSurfaceSample(path.points.back().position,
                                    position,
                                    sample == samples,
                                    request.settings.cellSize * 0.1F)) {
                if (path.points.size() >= straightBudget)
                    return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                          PathStatus::budgetExceeded,
                                          "ground surface-path point budget exhausted");
                path.points.push_back({position, 0, {}});
                pointReferences.push_back(segmentReference);
            }
        }
    }

    path.length = pathLength(path);
    path.cost = request.preferredCost.value_or(path.length);
    if (!materialize) {
        estimate->endpoint = path.points.back().position;
        estimate->cost = path.cost;
        return {partialCorridor ? PathStatus::partial : PathStatus::success,
                {},
                partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
    }

    if (options.postProcessing.maximumCorridorCells > 0
        && static_cast<std::size_t>(corridorCount) > options.postProcessing.maximumCorridorCells)
        return {PathStatus::budgetExceeded, {}, "ground corridor cell budget exceeded"};
    auto topology = ground::detail::captureCorridor(
        request.mesh,
        request.source,
        request.settings.cellHeight,
        std::span(corridor.data(), static_cast<std::size_t>(corridorCount)));
    if (!topology)
        return {PathStatus::noPath, {}, "ground corridor snapshot could not be captured"};
    path.topology.push_back({0, path.points.size() - 1, std::move(topology)});

    const float clearanceHorizon = std::max({options.traversal.preferredClearance,
                                             options.traversal.agentRadius * 4.0F,
                                             request.settings.agentRadius * 4.0F,
                                             request.settings.cellSize * 8.0F});
    const float automaticClearanceSpacing =
        std::max(request.settings.agentRadius * 4.0F, request.settings.cellSize * 4.0F);
    const float requestedClearanceSpacing = options.postProcessing.corridorSampleSpacing > 0.0F
                                                ? options.postProcessing.corridorSampleSpacing
                                                : automaticClearanceSpacing;
    const float clearanceSpacing =
        std::clamp(requestedClearanceSpacing, request.settings.cellSize, clearanceHorizon);
    std::vector<float> accumulatedDistances(path.points.size());
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        accumulatedDistances[index] =
            accumulatedDistances[index - 1]
            + distance(path.points[index - 1].position, path.points[index].position);
    }
    std::vector<std::size_t> clearanceSamples{0};
    for (std::size_t index = 1; index + 1 < path.points.size(); ++index) {
        if (accumulatedDistances[index] - accumulatedDistances[clearanceSamples.back()]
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
        if (rgnGroundQueryStatusFailed(query->findDistanceToWall(pointReferences[pointIndex],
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
        while (nextClearanceSample + 1 < clearanceSamples.size()
               && clearanceSamples[nextClearanceSample] < index)
            ++nextClearanceSample;
        const std::size_t previousClearanceSample =
            nextClearanceSample == 0 ? 0 : nextClearanceSample - 1;
        const float previousLowerBound =
            sampledClearances[previousClearanceSample]
            - (accumulatedDistances[index]
               - accumulatedDistances[clearanceSamples[previousClearanceSample]]);
        const float nextLowerBound = sampledClearances[nextClearanceSample]
                                     - (accumulatedDistances[clearanceSamples[nextClearanceSample]]
                                        - accumulatedDistances[index]);
        point.clearance =
            std::max({request.settings.agentRadius, previousLowerBound, nextLowerBound});
        path.minimumClearance = std::min(path.minimumClearance, point.clearance);
        path.corridor.push_back({point.position,
                                 {},
                                 std::max(0.0F, point.clearance - options.traversal.agentRadius),
                                 {}});

        path_detail::annotatePointMotion(
            path, index, options, std::numeric_limits<float>::epsilon());
        point.facingDirection = point.direction;
    }
    return {partialCorridor ? PathStatus::partial : PathStatus::success,
            std::move(path),
            partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
}
} // namespace rgn::ground::detail
