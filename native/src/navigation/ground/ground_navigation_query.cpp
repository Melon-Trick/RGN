#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_corridor_capture.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/ground_query_scratch.h>
#include <beyond_the_stars/navigation/ground/ground_query_trace_scope.h>
#include <beyond_the_stars/navigation/ground/ground_route_cost.h>
#include <beyond_the_stars/navigation/ground/ground_surface_rounding.h>
#include <beyond_the_stars/navigation/ground/traversal/ground_traversal_envelope.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/path_point_geometry.h>
#include <beyond_the_stars/planning/core/query_capability_validation.h>
#include <beyond_the_stars/planning/core/query_interruption.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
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

PathResult GroundNavigationProvider::findPathInternal(Vec3 start,
                                                      Vec3 goal,
                                                      const QueryOptions& options,
                                                      PathEstimate* estimate) const {
    if (!options.policies.generic)
        return findPathImpl(start, goal, options, estimate, nullptr);
    query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                   &options.execution);
    if (invocation.failed())
        return invocation.finish({});
    auto result = findPathImpl(start, goal, options, nullptr, &invocation);
    result = invocation.validatePath(
        std::move(result), {domain(), implementation_ ? implementation_->source : 0, revision()});
    if (estimate && result) {
        estimate->cost = result.path.cost;
        estimate->endpoint =
            result.path.points.empty() ? start : result.path.points.back().position;
    }
    return result;
}

PathResult GroundNavigationProvider::findPathImpl(Vec3 start,
                                                  Vec3 goal,
                                                  const QueryOptions& options,
                                                  PathEstimate* estimate,
                                                  query_detail::QueryPolicyInvocation* host) const {
    const bool materialize = estimate == nullptr;
    if (!valid() || !start.finite() || !goal.finite() || !options.valid())
        return {PathStatus::invalidRequest, {}, "invalid ground path request"};
    ground::detail::QueryScratch scratch(
        *implementation_->query,
        *implementation_->mesh,
        implementation_->queryInUse,
        options.execution.memoryBudget ? options.execution.memoryBudget : retainedBudget_);
    auto* query = scratch.get();
    if (!query)
        return {PathStatus::budgetExceeded, {}, "parallel Ground query scratch denied"};
    if (query_detail::unsupportedRequestedFeatures(queryCapabilities(), options) != 0)
        return {PathStatus::invalidRequest, {}, "requested ground query feature is unavailable"};
    if (options.search.algorithm == SearchAlgorithm::kinematicAStar)
        return {PathStatus::invalidRequest, {}, "ground does not implement kinematic A*"};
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
    filter.setUniformCost(options.search.algorithm == SearchAlgorithm::dijkstra);
    filter.setIncludeFlags(1);
    filter.setExcludeFlags(0);
    filter.setAbortCallback(&groundQueryShouldAbort, &options);
    std::unique_ptr<RouteCostContext> routeCost;
    if (options.traversal.clearanceWeight > 0 || options.traversal.slopeWeight > 0
        || options.traversal.actionWeight > 0 || options.traversal.fixedTraversalCost > 0 || host) {
        routeCost = std::make_unique<RouteCostContext>(options.traversal,
                                                       implementation_->settings.agentRadius);
        if (btsGroundQueryStatusFailed(routeCost->clearance.init(implementation_->mesh, 128)))
            return {PathStatus::budgetExceeded, {}, "ground preference scratch unavailable"};
        routeCost->wallFilter.setIncludeFlags(1);
        routeCost->wallFilter.setExcludeFlags(0);
        routeCost->wallFilter.setAbortCallback(&groundQueryShouldAbort, &options);
        filter.setCostCallback(&RouteCostContext::cost, routeCost.get());
        routeCost->host = host;
        routeCost->context = {domain(), implementation_->source, revision()};
        if (host && host->uses(QueryPolicyOperation::heuristic))
            filter.setHeuristicCallback(&RouteCostContext::heuristic, routeCost.get());
    }
    btsGroundQueryPolyRef startReference{};
    btsGroundQueryPolyRef goalReference{};
    float nearestStart[3]{};
    float nearestGoal[3]{};
    if (btsGroundQueryStatusFailed(
            query->findNearestPoly(startPosition, extent, &filter, &startReference, nearestStart))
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
        estimate->endpoint = trace.projectedStart;
        return {PathStatus::success, {}, {}};
    }
    if (btsGroundQueryStatusFailed(
            query->findNearestPoly(goalPosition, extent, &filter, &goalReference, nearestGoal))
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
    filter.setMaximumExpandedNodes(static_cast<unsigned int>(
        std::min(options.search.maximumExpandedNodes,
                 static_cast<std::size_t>(std::numeric_limits<unsigned int>::max()))));
    // Query kernels initialize the output prefix; avoid zeroing unused tails on each estimate.
    auto corridorStorage = std::make_unique_for_overwrite<btsGroundQueryPolyRef[]>(polygonBudget);
    std::span corridor(corridorStorage.get(), polygonBudget);
    int corridorCount{};
    const btsGroundQueryStatus corridorStatus = query->findPath(startReference,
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
    float preferredCost = 0;
    if (routeCost && corridorCount > 0) {
        btsGroundQueryNode* nodes[BTS_GROUND_QUERY_MAX_STATES_PER_NODE]{};
        const auto count =
            query->getNodePool()->findNodes(corridor[static_cast<std::size_t>(corridorCount - 1)],
                                            nodes,
                                            BTS_GROUND_QUERY_MAX_STATES_PER_NODE);
        preferredCost = std::numeric_limits<float>::infinity();
        for (unsigned int i = 0; i < count; ++i)
            preferredCost = std::min(preferredCost, nodes[i]->cost);
        if (!std::isfinite(preferredCost))
            preferredCost = 0;
    }
    if (host && host->uses(QueryPolicyOperation::traversalCost) && corridorCount == 1
        && startReference == goalReference) {
        QueryPolicyContext context{domain(), implementation_->source, revision()};
        context.from = trace.projectedStart;
        context.to = trace.projectedGoal;
        context.fromReference = startReference;
        context.toReference = goalReference;
        preferredCost = host->evaluate(
            context, QueryPolicyOperation::traversalCost, distance(context.from, context.to));
    }
    const bool customCost = host && host->uses(QueryPolicyOperation::traversalCost);
    const btsGroundQueryNodePool* exploredNodes = query->getNodePool();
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
            || btsGroundQueryStatusDetail(corridorStatus, BTS_GROUND_QUERY_OUT_OF_NODES)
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
        query->findStraightPath(nearestStart,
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
    if (btsGroundQueryStatusFailed(
            query->closestPointOnPoly(startReference, straight.data(), surfaceStart, nullptr)))
        return failExtraction(GroundPathExtractionFailure::surfaceProjection,
                              PathStatus::noPath,
                              "ground surface projection failed at the path origin");
    std::copy(surfaceStart, surfaceStart + 3, straight.begin());

    const bool containsTraversalLink =
        std::ranges::any_of(flags.begin(), flags.begin() + straightCount, [](unsigned char flag) {
            return (flag & BTS_GROUND_QUERY_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;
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
        estimate->cost = routeCost && (preferredCost > 0 || customCost) ? preferredCost : length;
        return {partialCorridor ? PathStatus::partial : PathStatus::success,
                {},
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

            if (!ground::withinTraversalEnvelope(
                    takeoffPosition, landingPosition, implementation_->settings))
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
                    query->getPolyHeight(segmentReference, probe, &nextHeight))) {
                position = {probe[0], probe[2], nextHeight};
            } else {
                bool overSurface{};
                if (segmentReference == 0
                    || btsGroundQueryStatusFailed(query->closestPointOnPoly(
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
            if (!ground::detail::roundSurfacePoint(
                    *implementation_->mesh, segmentReference, position))
                return failExtraction(GroundPathExtractionFailure::surfaceProjection,
                                      PathStatus::noPath,
                                      "ground surface sample is outside its detailed polygon");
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
    path.cost = routeCost && (preferredCost > 0 || customCost) ? preferredCost : path.length;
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
        if (btsGroundQueryStatusFailed(query->findDistanceToWall(pointReferences[pointIndex],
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
            std::max({implementation_->settings.agentRadius, previousLowerBound, nextLowerBound});
        path.minimumClearance = std::min(path.minimumClearance, point.clearance);
        path.corridor.push_back({point.position,
                                 {},
                                 std::max(0.0F, point.clearance - options.traversal.agentRadius),
                                 {}});

        path_detail::annotatePointMotion(
            path, index, options, std::numeric_limits<float>::epsilon());
        point.facingDirection = point.direction;
    }
    commitTrace(partialCorridor ? GroundDebugQueryState::corridorPartial
                                : GroundDebugQueryState::success);
    return {partialCorridor ? PathStatus::partial : PathStatus::success,
            std::move(path),
            partialCorridor ? "partial ground path to the nearest reachable frontier" : ""};
}

} // namespace beyond_the_stars
