#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/navigation/surface/surface_pathfinder.h>
#include <beyond_the_stars/navigation/surface/surface_query_capabilities.h>
#include <beyond_the_stars/navigation/surface/surface_route_builder.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/path_point_geometry.h>
#include <beyond_the_stars/planning/core/query_capability_validation.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <optional>
#include <queue>
#include <vector>

namespace beyond_the_stars::surface_detail {
namespace {

struct SearchRecord {
    float cost{std::numeric_limits<float>::infinity()};
    std::size_t parent{invalidPatchIndex};
    bool closed{};
};

struct SearchQueueEntry {
    float score{};
    std::size_t patch{};
};

struct SearchQueueOrder {
    bool operator()(const SearchQueueEntry& first, const SearchQueueEntry& second) const noexcept {
        return first.score != second.score ? first.score > second.score
                                           : first.patch > second.patch;
    }
};

std::optional<PathResult> interrupted(const QueryOptions& options) {
    if (options.execution.cancellationRequested()) {
        return PathResult{PathStatus::cancelled, {}, "surface query cancelled"};
    }
    if (std::chrono::steady_clock::now() >= options.execution.deadline) {
        return PathResult{PathStatus::timedOut, {}, "surface query deadline exceeded"};
    }
    return std::nullopt;
}

} // namespace

PathResult SurfacePathfinder::find(const SurfaceGraph& graph,
                                   Vec3 start,
                                   Vec3 goal,
                                   const QueryOptions& options,
                                   foundation_detail::BudgetMemoryResource* memory,
                                   query_detail::QueryPolicyInvocation* policy) {
    if (!start.finite() || !goal.finite() || !options.valid()) {
        return {PathStatus::invalidRequest, {}, "invalid surface path request"};
    }
    if (query_detail::unsupportedRequestedFeatures(navigation_detail::surfaceQueryCapabilities(),
                                                   options)
        != 0)
        return {PathStatus::invalidRequest, {}, "requested surface query feature is unavailable"};
    if (options.search.algorithm == SearchAlgorithm::kinematicAStar)
        return {PathStatus::invalidRequest, {}, "surface does not implement kinematic A*"};
    if (auto interruption = interrupted(options))
        return *interruption;
    if (graph.patches.empty()) {
        return {PathStatus::invalidRequest, {}, "surface provider has not been built"};
    }

    const SurfaceProjection projectedStart = projectOntoSurface(start, graph);
    const SurfaceProjection projectedGoal = projectOntoSurface(goal, graph);
    if (projectedStart.patch == invalidPatchIndex || projectedGoal.patch == invalidPatchIndex) {
        return {PathStatus::noPath, {}, "start or goal is outside the surface projection range"};
    }

    foundation_detail::BudgetVector<SearchRecord> records(graph.patches.size(), memory);
    std::priority_queue<SearchQueueEntry,
                        foundation_detail::BudgetVector<SearchQueueEntry>,
                        SearchQueueOrder>
        pending{SearchQueueOrder{}, foundation_detail::BudgetVector<SearchQueueEntry>{memory}};
    records[projectedStart.patch].cost = 0.0F;
    pending.push({0.0F, projectedStart.patch});

    std::size_t expanded{};
    bool reached{};
    while (!pending.empty() && expanded < options.search.maximumExpandedNodes) {
        if (auto interruption = interrupted(options))
            return *interruption;
        const SearchQueueEntry current = pending.top();
        pending.pop();
        SearchRecord& currentRecord = records[current.patch];
        if (currentRecord.closed)
            continue;
        currentRecord.closed = true;
        ++expanded;
        if (current.patch == projectedGoal.patch) {
            reached = true;
            break;
        }

        const SurfacePatch& currentPatch = graph.patches[current.patch];
        for (const auto& portal : currentPatch.neighbours) {
            const std::size_t neighbour = portal.patch;
            const SurfacePatch& next = graph.patches[neighbour];
            SearchRecord& nextRecord = records[neighbour];
            if (!next.enabled || nextRecord.closed)
                continue;
            float step =
                distance(currentPatch.center, next.center)
                + graph.settings.normalChangeCost
                      * surfaceNormalAngle(currentPatch.normal, next.normal)
                + options.traversal.fixedTraversalCost
                + options.traversal.slopeWeight * std::abs(currentPatch.center.z - next.center.z);
            QueryPolicyContext context{navigation_domains::surface,
                                       graph.source,
                                       graph.revision,
                                       0,
                                       0,
                                       currentPatch.center,
                                       next.center,
                                       currentPatch.id,
                                       next.id};
            if (policy) {
                if (!policy->allows(context))
                    continue;
                step = policy->evaluate(context, QueryPolicyOperation::traversalCost, step);
            }
            if (!std::isfinite(step))
                continue;
            const float candidate = currentRecord.cost + step;
            if (candidate + 1.0e-6F >= nextRecord.cost)
                continue;
            nextRecord.cost = candidate;
            nextRecord.parent = current.patch;
            float heuristic = distance(next.center, projectedGoal.point);
            if (policy && options.search.algorithm != SearchAlgorithm::dijkstra) {
                context.from = next.center;
                context.to = projectedGoal.point;
                context.fromReference = next.id;
                context.toReference = graph.patches[projectedGoal.patch].id;
                heuristic = policy->evaluate(context, QueryPolicyOperation::heuristic, heuristic);
            }
            if (!std::isfinite(heuristic))
                continue;
            pending.push({candidate
                              + (options.search.algorithm == SearchAlgorithm::dijkstra
                                     ? 0.F
                                     : options.search.heuristicWeight * heuristic),
                          neighbour});
        }
    }

    if (!reached) {
        return {pending.empty() ? PathStatus::noPath : PathStatus::budgetExceeded,
                {},
                pending.empty() ? "no connected surface route"
                                : "surface expansion budget exhausted"};
    }

    foundation_detail::BudgetVector<std::size_t> chain{memory};
    for (std::size_t patch = projectedGoal.patch; patch != invalidPatchIndex;
         patch = records[patch].parent) {
        chain.push_back(patch);
    }
    std::reverse(chain.begin(), chain.end());

    auto reconstructed =
        buildSurfaceRoute(graph, chain, projectedStart.point, projectedGoal.point, options, memory);
    if (!reconstructed)
        return reconstructed;
    auto& path = reconstructed.path;
    path.expandedNodes = expanded;
    path.volumeRevision = graph.revision;
    path.length = pathLength(path);
    path.cost = path.length;
    for (std::size_t index = 1; index < chain.size(); ++index) {
        path.cost += graph.settings.normalChangeCost
                         * surfaceNormalAngle(graph.patches[chain[index - 1]].normal,
                                              graph.patches[chain[index]].normal)
                     + options.traversal.fixedTraversalCost
                     + options.traversal.slopeWeight
                           * std::abs(graph.patches[chain[index - 1]].center.z
                                      - graph.patches[chain[index]].center.z);
    }

    for (std::size_t index = 0; index < path.points.size(); ++index)
        path_detail::annotatePointMotion(path, index, options, 1e-5F, false);
    if (policy && policy->uses(QueryPolicyOperation::traversalCost)) {
        if (chain.size() == 1) {
            QueryPolicyContext context{navigation_domains::surface, graph.source, graph.revision};
            context.from = projectedStart.point;
            context.to = projectedGoal.point;
            path.cost = policy->evaluate(context, QueryPolicyOperation::traversalCost, path.length);
        } else
            path.cost = records[projectedGoal.patch].cost;
    }
    return reconstructed;
}

} // namespace beyond_the_stars::surface_detail
