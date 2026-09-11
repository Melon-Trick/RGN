#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_corridor_capture.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/ground_query_trace_scope.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/path_point_geometry.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>

#include <algorithm>
#include <atomic>
#include <chrono>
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
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

std::uint64_t nextGroundSource() {
    static std::atomic_uint64_t nextSource{1};
    return nextSource.fetch_add(1, std::memory_order_relaxed);
}

[[nodiscard]] bool groundQueryShouldAbort(const void* context) {
    const auto& options = *static_cast<const QueryOptions*>(context);
    return options.execution.cancellationRequested()
           || std::chrono::steady_clock::now() >= options.execution.deadline;
}

[[nodiscard]] std::optional<PathResult> interruptedQuery(const QueryOptions& options) {
    const auto status = query_detail::interruptionStatus(options.execution);
    if (status == PathStatus::cancelled)
        return PathResult{PathStatus::cancelled, {}, "ground query cancelled"};
    if (status == PathStatus::timedOut)
        return PathResult{PathStatus::timedOut, {}, "ground query deadline exceeded"};
    return std::nullopt;
}

[[nodiscard]] std::size_t estimatedSurfacePointCapacity(std::span<const float> straight,
                                                        std::span<const unsigned char> flags,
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

GroundNavigationProvider::Implementation::Implementation() : source(nextGroundSource()) {}

GroundNavigationProvider::Implementation::~Implementation() {
    if (query)
        btsGroundQueryFreeNavMeshQuery(query);
    if (mesh)
        btsGroundQueryFreeNavMesh(mesh);
}

GroundNavigationProvider::GroundNavigationProvider(
    std::shared_ptr<RetainedMemoryBudget> retainedBudget)
    : retainedBudget_(std::move(retainedBudget)) {}
GroundNavigationProvider::~GroundNavigationProvider() = default;
GroundNavigationProvider::GroundNavigationProvider(GroundNavigationProvider&&) noexcept = default;
GroundNavigationProvider&
GroundNavigationProvider::operator=(GroundNavigationProvider&&) noexcept = default;

bool GroundNavigationProvider::valid() const noexcept {
    return implementation_ && implementation_->mesh && implementation_->query;
}

PathResult
GroundNavigationProvider::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    return findPathInternal(start, goal, options, true);
}
PathEstimate
GroundNavigationProvider::estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    PathResult result = findPathInternal(start, goal, options, false);
    const Vec3 endpoint = result.path.points.empty() ? start : result.path.points.back().position;
    // Independently rasterized tiles can disagree within one voxel. Keep those projections
    // eligible without admitting another navigable floor: two uncertainty intervals together
    // span at most half the baked body clearance.
    const float tolerance =
        implementation_ ? std::min(std::hypot(std::sqrt(2.0F) * implementation_->settings.cellSize,
                                              implementation_->settings.cellHeight),
                                   implementation_->settings.agentHeight * 0.25F)
                        : 0.0F;
    return {result.status,
            result.path.cost,
            endpoint,
            std::nullopt,
            std::move(result.message),
            tolerance};
}

PathResult GroundNavigationProvider::findPathInternal(Vec3 start,
                                                      Vec3 goal,
                                                      const QueryOptions& options,
                                                      bool materialize) const {
    if (!valid() || !start.finite() || !goal.finite() || !options.valid()
        || options.policies.queryFilter || options.policies.traversalCostCalculator)
        return {PathStatus::invalidRequest, {}, "invalid ground path request"};
    if (options.traversal.agentRadius > implementation_->settings.agentRadius)
        return {PathStatus::invalidRequest,
                {},
                "query agent radius exceeds the baked ground-navigation radius"};
    if (auto interruption = interruptedQuery(options))
        return *interruption;

    Implementation::QueryTrace trace;
    trace.start = start;
    trace.goal = goal;
    const bool collectQueryTrace =
        materialize && ground::detail::groundQueryTraceCollectionEnabled();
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
    filter.setAbortCallback(&groundQueryShouldAbort, &options);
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
    if (!materialize && start == goal) {
        // A point projection needs neither a corridor search nor funnel buffers. findNearestPoly
        // already returns the detailed surface point; retain the estimate's zero-length contract.
        if (auto interruption = interruptedQuery(options))
            return *interruption;
        Path projected;
        projected.points.push_back({trace.projectedStart});
        return {PathStatus::success, std::move(projected), {}};
    }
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
    // Query kernels initialize their output prefix. Keep the configured capacities,
    // but avoid zeroing the unused tails on every local route estimate.
    auto corridorStorage = std::make_unique_for_overwrite<btsGroundQueryPolyRef[]>(polygonBudget);
    std::span corridor(corridorStorage.get(), polygonBudget);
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
    if (btsGroundQueryStatusDetail(corridorStatus, BTS_GROUND_QUERY_QUERY_ABORTED)) {
        if (auto interruption = interruptedQuery(options))
            return *interruption;
        return {PathStatus::cancelled, {}, "ground query aborted"};
    }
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
    // Link lookup must search only initialized references, not the unused capacity.
    corridor = corridor.first(static_cast<std::size_t>(corridorCount));
    auto straightStorage = std::make_unique_for_overwrite<float[]>(straightBudget * 3U);
    auto flagsStorage = std::make_unique_for_overwrite<unsigned char[]>(straightBudget);
    auto referencesStorage =
        std::make_unique_for_overwrite<btsGroundQueryPolyRef[]>(straightBudget);
    std::span straight(straightStorage.get(), straightBudget * 3U);
    std::span flags(flagsStorage.get(), straightBudget);
    std::span references(referencesStorage.get(), straightBudget);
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

    // The funnel clamps boundary endpoints using simplified polygon edges. Their height can
    // differ from the detailed walkable surface, even after findNearestPoly projected correctly.
    // Restore the detailed origin before estimating or sampling: otherwise the first sample
    // invents a vertical step. This is one bounded polygon projection, not a relaxed climb limit.
    float surfaceStart[3]{};
    if (btsGroundQueryStatusFailed(implementation_->query->closestPointOnPoly(
            startReference, straight.data(), surfaceStart, nullptr)))
        return failExtraction(GroundPathExtractionFailure::surfaceProjection,
                              PathStatus::noPath,
                              "ground surface projection failed at the path origin");
    std::copy(surfaceStart, surfaceStart + 3, straight.begin());

    const bool containsTraversalLink =
        std::ranges::any_of(flags.begin(), flags.begin() + straightCount, [](unsigned char flag) {
            return (flag & BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;
        });
    if (!materialize && !containsTraversalLink) {
        Path estimate;
        estimate.expandedNodes = static_cast<std::size_t>(corridorCount);
        estimate.points.reserve(static_cast<std::size_t>(straightCount));
        for (int index = 0; index < straightCount; ++index) {
            const std::size_t offset = static_cast<std::size_t>(index) * 3U;
            const Vec3 position{straight[offset], straight[offset + 2U], straight[offset + 1U]};
            if (estimate.points.empty()
                || distanceSquared(estimate.points.back().position, position) > 1.0e-8F)
                estimate.points.push_back({position, 0, {}});
        }
        estimate.length = pathLength(estimate);
        estimate.cost = estimate.length;
        return {partialCorridor ? PathStatus::partial : PathStatus::success,
                std::move(estimate),
                partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
    }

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
            const btsGroundQueryPolyRef landingReference =
                landingPolygon != corridor.end() ? *landingPolygon : goalReference;
            segmentReference = landingReference;
            const Vec3 landing{landingPosition[0], landingPosition[2], landingPosition[1]};
            if (path.points.size() >= straightBudget)
                return failExtraction(GroundPathExtractionFailure::outputPointBudget,
                                      PathStatus::budgetExceeded,
                                      "ground surface-path point budget exhausted");
            path.points.push_back({landing, 0, {}});
            pointReferences.push_back(landingReference);
            path.discontinuities.push_back({implementation_->source,
                                            connectionReference,
                                            takeoffPoint,
                                            path.points.size() - 1});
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

    path.length = pathLength(path);
    path.cost = path.length;
    if (!materialize)
        return {partialCorridor ? PathStatus::partial : PathStatus::success,
                std::move(path),
                partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};

    auto topology = ground::detail::captureCorridor(
        *implementation_->mesh,
        implementation_->source,
        implementation_->settings.cellHeight,
        std::span(corridor.data(), static_cast<std::size_t>(corridorCount)));
    if (!topology)
        return {PathStatus::noPath, {}, "ground corridor snapshot could not be captured"};
    path.topology.push_back({0, path.points.size() - 1, std::move(topology)});

    const float clearanceHorizon = std::max({options.traversal.preferredClearance,
                                             options.traversal.agentRadius * 4.0F,
                                             implementation_->settings.agentRadius * 4.0F,
                                             implementation_->settings.cellSize * 8.0F});
    const float automaticClearanceSpacing = std::max(implementation_->settings.agentRadius * 4.0F,
                                                     implementation_->settings.cellSize * 4.0F);
    const float requestedClearanceSpacing = options.postProcessing.corridorSampleSpacing > 0.0F
                                                ? options.postProcessing.corridorSampleSpacing
                                                : automaticClearanceSpacing;
    const float clearanceSpacing =
        std::clamp(requestedClearanceSpacing, implementation_->settings.cellSize, clearanceHorizon);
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
        const auto [previous, next, incoming, outgoing, direction] =
            path_detail::pointGeometry(path, index);
        point.direction = direction;
        point.facingDirection = point.direction;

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
            std::max({implementation_->settings.agentRadius, previousLowerBound, nextLowerBound});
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
    commitTrace(partialCorridor ? GroundDebugQueryState::corridorPartial
                                : GroundDebugQueryState::success);
    return {partialCorridor ? PathStatus::partial : PathStatus::success,
            std::move(path),
            partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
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
