#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_corridor_materialization.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/ground_navigation_state.h>
#include <rgn/navigation/ground/ground_query_projection.h>
#include <rgn/navigation/ground/ground_query_scratch.h>
#include <rgn/navigation/ground/ground_query_trace_scope.h>
#include <rgn/navigation/ground/ground_query_work.h>
#include <rgn/navigation/ground/ground_route_cost.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_capability_validation.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/core/query_waypoint_proposals.h>
#include <rgn/planning/core/query_waypoint_route.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <ground_query.h>
#include <ground_query_mesh.h>
#include <ground_query_node.h>
#include <ground_query_status.h>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace rgn {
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

} // namespace

PathResult GroundNavigationProvider::findPathInternal(Vec3 start,
                                                      Vec3 goal,
                                                      const QueryOptions& options,
                                                      PathEstimate* estimate) const {
    if (!options.policies.generic)
        return findPathImpl(start, goal, options, estimate, nullptr);
    const auto policy = options.policies.generic;
    const auto publication = implementation_;
    const auto memory =
        options.execution.memoryBudget ? options.execution.memoryBudget : retainedBudget_;
    query_detail::QueryPolicyInvocation invocation(policy.get(), &options.execution);
    if (invocation.failed())
        return invocation.finish({});
    const auto* proposals = dynamic_cast<const query_detail::QueryWaypointProposals*>(policy.get());
    ground::detail::QueryWork work{options.search.maximumExpandedNodes, memory};
    const QueryPolicyContext context{
        domain(), publication ? publication->source : 0, publication ? publication->source : 0};
    auto result =
        findPathImpl(start, goal, options, nullptr, &invocation, proposals ? &work : nullptr);
    if (implementation_ != publication)
        return {PathStatus::staleVolume, {}, "ground query source changed"};
    result = invocation.validatePath(std::move(result), context);
    if (implementation_ != publication)
        return {PathStatus::staleVolume, {}, "ground query source changed"};
    if (result.status == PathStatus::noPath && invocation.rejectedPath() && proposals) {
        const auto subquery = [&](Vec3 from, Vec3 to) -> PathResult {
            if (implementation_ != publication)
                return {PathStatus::staleVolume, {}, "ground waypoint source changed"};
            auto leg = findPathImpl(from, to, options, nullptr, &invocation, &work);
            if (implementation_ != publication)
                return {PathStatus::staleVolume, {}, "ground waypoint source changed"};
            leg = invocation.validatePath(std::move(leg), context);
            if (implementation_ != publication)
                return {PathStatus::staleVolume, {}, "ground waypoint source changed"};
            return leg;
        };
        const auto maximumCells = options.postProcessing.maximumCorridorCells
                                      ? std::min(publication->settings.maximumPathPolygons,
                                                 options.postProcessing.maximumCorridorCells)
                                      : publication->settings.maximumPathPolygons;
        auto refined = query_detail::planWaypointRoute(
            *proposals,
            context,
            start,
            goal,
            query_detail::WaypointSubquery(subquery),
            {publication->settings.maximumStraightPathPoints, maximumCells, memory.get()},
            options.execution);
        if (refined.status != PathStatus::noPath)
            result = std::move(refined);
    }
    if (implementation_ != publication)
        return {PathStatus::staleVolume, {}, "ground query source changed"};
    result = invocation.finish(std::move(result));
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
                                                  query_detail::QueryPolicyInvocation* host,
                                                  ground::detail::QueryWork* work) const {
    // Pin one immutable build for the whole synchronous query. O(1) ownership
    // and auxiliary storage; callbacks may replace the provider publication,
    // but cannot mix meshes, pools, stamps or settings in this invocation.
    // Shared-owner release/reclamation costs remain outside this bound.
    const auto publication = implementation_;
    const bool materialize = estimate == nullptr;
    if (!publication || !publication->mesh || !publication->query || !start.finite()
        || !goal.finite() || !options.valid())
        return {PathStatus::invalidRequest, {}, "invalid ground path request"};
    ground::detail::QueryScratch scratch(
        *publication->query,
        *publication->mesh,
        publication->queryInUse,
        work ? work->memory
             : (options.execution.memoryBudget ? options.execution.memoryBudget : retainedBudget_));
    if (implementation_ != publication)
        return {PathStatus::staleVolume, {}, "ground query source changed"};
    auto* query = scratch.get();
    if (!query)
        return {PathStatus::budgetExceeded, {}, "parallel Ground query scratch denied"};
    if (query_detail::unsupportedRequestedFeatures(queryCapabilities(), options) != 0)
        return {PathStatus::invalidRequest, {}, "requested ground query feature is unavailable"};
    if (options.search.algorithm == SearchAlgorithm::kinematicAStar)
        return {PathStatus::invalidRequest, {}, "ground does not implement kinematic A*"};
    if (options.traversal.agentRadius > publication->settings.agentRadius)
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
        std::scoped_lock lock(publication->traceMutex);
        publication->lastTrace = trace;
    };

    const float startPosition[3]{start.x, start.z, start.y};
    const float goalPosition[3]{goal.x, goal.z, goal.y};
    const auto extent = ground::detail::projectionExtents(publication->settings);
    rgnGroundQueryQueryFilter filter;
    filter.setUniformCost(options.search.algorithm == SearchAlgorithm::dijkstra);
    filter.setIncludeFlags(1);
    filter.setExcludeFlags(0);
    filter.setAbortCallback(&groundQueryShouldAbort, &options);
    std::unique_ptr<RouteCostContext> routeCost;
    if (options.traversal.clearanceWeight > 0 || options.traversal.slopeWeight > 0
        || options.traversal.actionWeight > 0 || options.traversal.fixedTraversalCost > 0 || host) {
        routeCost = std::make_unique<RouteCostContext>(options.traversal,
                                                       publication->settings.agentRadius);
        if (rgnGroundQueryStatusFailed(routeCost->clearance.init(publication->mesh, 128)))
            return {PathStatus::budgetExceeded, {}, "ground preference scratch unavailable"};
        routeCost->wallFilter.setIncludeFlags(1);
        routeCost->wallFilter.setExcludeFlags(0);
        routeCost->wallFilter.setAbortCallback(&groundQueryShouldAbort, &options);
        filter.setCostCallback(&RouteCostContext::cost, routeCost.get());
        routeCost->host = host;
        routeCost->context = {domain(), publication->source, publication->source};
        if (host && host->uses(QueryPolicyOperation::heuristic))
            filter.setHeuristicCallback(&RouteCostContext::heuristic, routeCost.get());
    }
    rgnGroundQueryPolyRef startReference{};
    rgnGroundQueryPolyRef goalReference{};
    float nearestStart[3]{};
    float nearestGoal[3]{};
    if (rgnGroundQueryStatusFailed(query->findNearestPoly(
            startPosition, extent.data(), &filter, &startReference, nearestStart))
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
    if (rgnGroundQueryStatusFailed(query->findNearestPoly(
            goalPosition, extent.data(), &filter, &goalReference, nearestGoal))
        || goalReference == 0) {
        commitTrace(GroundDebugQueryState::goalProjectionFailed);
        return {PathStatus::noPath, {}, "goal is outside the ground navmesh projection range"};
    }
    trace.goalReference = goalReference;
    trace.projectedGoal = {nearestGoal[0], nearestGoal[2], nearestGoal[1]};
    trace.hasProjectedGoal = true;

    const auto remainingWork = work ? work->remaining : options.search.maximumExpandedNodes;
    if (!remainingWork)
        return {PathStatus::budgetExceeded, {}, "ground cumulative search budget exhausted"};
    const std::size_t polygonBudget =
        std::min({publication->settings.maximumPathPolygons,
                  remainingWork,
                  static_cast<std::size_t>(std::numeric_limits<int>::max())});
    filter.setMaximumExpandedNodes(static_cast<unsigned int>(std::min(
        remainingWork, static_cast<std::size_t>(std::numeric_limits<unsigned int>::max()))));
    // Query kernels initialize the output prefix; avoid zeroing unused tails on each estimate.
    auto corridorStorage = std::make_unique_for_overwrite<rgnGroundQueryPolyRef[]>(polygonBudget);
    std::span corridor(corridorStorage.get(), polygonBudget);
    int corridorCount{};
    unsigned int expanded{};
    const rgnGroundQueryStatus corridorStatus = query->findPath(startReference,
                                                                goalReference,
                                                                nearestStart,
                                                                nearestGoal,
                                                                &filter,
                                                                corridor.data(),
                                                                &corridorCount,
                                                                static_cast<int>(corridor.size()),
                                                                work ? &expanded : nullptr);
    if (work && !work->consume(expanded))
        return {PathStatus::budgetExceeded, {}, "ground cumulative work accounting refused"};
    if (rgnGroundQueryStatusDetail(corridorStatus, RGN_GROUND_QUERY_QUERY_ABORTED)) {
        if (auto interruption = interruptedQuery(options))
            return *interruption;
        return {PathStatus::cancelled, {}, "ground query aborted"};
    }
    if (implementation_ != publication)
        return {PathStatus::staleVolume, {}, "ground query source changed"};
    float preferredCost = 0;
    if (routeCost && corridorCount > 0) {
        rgnGroundQueryNode* nodes[RGN_GROUND_QUERY_MAX_STATES_PER_NODE]{};
        const auto count =
            query->getNodePool()->findNodes(corridor[static_cast<std::size_t>(corridorCount - 1)],
                                            nodes,
                                            RGN_GROUND_QUERY_MAX_STATES_PER_NODE);
        preferredCost = std::numeric_limits<float>::infinity();
        for (unsigned int i = 0; i < count; ++i)
            preferredCost = std::min(preferredCost, nodes[i]->cost);
        if (!std::isfinite(preferredCost))
            preferredCost = 0;
    }
    if (host && host->uses(QueryPolicyOperation::traversalCost) && corridorCount == 1
        && startReference == goalReference) {
        QueryPolicyContext context{domain(), publication->source, publication->source};
        context.from = trace.projectedStart;
        context.to = trace.projectedGoal;
        context.fromReference = startReference;
        context.toReference = goalReference;
        preferredCost = host->evaluate(
            context, QueryPolicyOperation::traversalCost, distance(context.from, context.to));
    }
    const bool customCost = host && host->uses(QueryPolicyOperation::traversalCost);
    const rgnGroundQueryNodePool* exploredNodes = query->getNodePool();
    if (collectQueryTrace && exploredNodes) {
        trace.explored.reserve(static_cast<std::size_t>(exploredNodes->getNodeCount()));
        for (int index = 1; index <= exploredNodes->getNodeCount(); ++index) {
            const rgnGroundQueryNode* node =
                exploredNodes->getNodeAtIdx(static_cast<unsigned int>(index));
            if (node && (node->flags & RGN_GROUND_QUERY_NODE_CLOSED) != 0)
                trace.explored.push_back(node->id);
        }
    }
    if (collectQueryTrace && corridorCount > 0)
        trace.corridor.assign(corridor.begin(), corridor.begin() + corridorCount);
    if (rgnGroundQueryStatusFailed(corridorStatus) || corridorCount <= 0) {
        commitTrace(GroundDebugQueryState::corridorFailed);
        return {PathStatus::noPath, {}, "ground query could not find a polygon corridor"};
    }
    const bool partialCorridor =
        corridor[static_cast<std::size_t>(corridorCount - 1)] != goalReference;
    if (partialCorridor && !options.search.allowPartial) {
        if (rgnGroundQueryStatusDetail(corridorStatus, RGN_GROUND_QUERY_BUFFER_TOO_SMALL)
            || rgnGroundQueryStatusDetail(corridorStatus, RGN_GROUND_QUERY_OUT_OF_NODES)
            || static_cast<std::size_t>(corridorCount) >= corridor.size()) {
            commitTrace(GroundDebugQueryState::budgetExceeded);
            return {PathStatus::budgetExceeded, {}, "ground polygon budget exhausted"};
        }
        commitTrace(GroundDebugQueryState::corridorPartial);
        return {PathStatus::noPath, {}, "ground polygon corridor does not reach the goal"};
    }
    const auto preferred = routeCost && (preferredCost > 0 || customCost)
                               ? std::optional{preferredCost}
                               : std::nullopt;
    ground::detail::CorridorQuery materialization{
        *publication->mesh,
        *query,
        publication->settings,
        publication->source,
        corridor.first(static_cast<std::size_t>(corridorCount)),
        startReference,
        goalReference,
        nearestStart,
        nearestGoal,
        options,
        filter,
        partialCorridor,
        preferred};
    auto result =
        ground::detail::materializeCorridor(materialization, estimate, trace.extractionFailure);
    if (trace.extractionFailure != GroundPathExtractionFailure::none)
        commitTrace(GroundDebugQueryState::pathExtractionFailed);
    else if (materialize && result)
        commitTrace(partialCorridor ? GroundDebugQueryState::corridorPartial
                                    : GroundDebugQueryState::success);
    if (implementation_ != publication)
        return {PathStatus::staleVolume, {}, "ground query source changed"};
    return result;
}

} // namespace rgn
