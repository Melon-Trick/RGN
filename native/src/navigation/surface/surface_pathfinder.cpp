#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/navigation/surface/surface_pathfinder.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <queue>
#include <utility>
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
        return first.score > second.score;
    }
};

bool validRequest(Vec3 start, Vec3 goal, const QueryOptions& options) noexcept {
    return start.finite() && goal.finite() && options.search.maximumExpandedNodes > 0
           && std::isfinite(options.search.heuristicWeight)
           && options.search.heuristicWeight >= 0.0F
           && std::isfinite(options.traversal.fixedTraversalCost)
           && options.traversal.fixedTraversalCost >= 0.0F
           && std::isfinite(options.traversal.agentRadius) && options.traversal.agentRadius == 0.0F
           && !options.policies.queryFilter && !options.policies.traversalCostCalculator;
}

std::optional<PathResult> interrupted(const QueryOptions& options) {
    if (options.execution.cancellationFlag && options.execution.cancellationFlag->load()) {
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
                                   const QueryOptions& options) {
    if (!validRequest(start, goal, options)) {
        return {PathStatus::invalidRequest, {}, "invalid surface path request"};
    }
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

    std::vector<SearchRecord> records(graph.patches.size());
    std::priority_queue<SearchQueueEntry, std::vector<SearchQueueEntry>, SearchQueueOrder> pending;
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
        for (const std::size_t neighbour : currentPatch.neighbours) {
            const SurfacePatch& next = graph.patches[neighbour];
            SearchRecord& nextRecord = records[neighbour];
            if (!next.enabled || nextRecord.closed)
                continue;
            const float candidate = currentRecord.cost + distance(currentPatch.center, next.center)
                                    + graph.settings.normalChangeCost
                                          * surfaceNormalAngle(currentPatch.normal, next.normal)
                                    + options.traversal.fixedTraversalCost;
            if (candidate + 1.0e-6F >= nextRecord.cost)
                continue;
            nextRecord.cost = candidate;
            nextRecord.parent = current.patch;
            const float heuristic = distance(next.center, projectedGoal.point);
            pending.push({candidate + options.search.heuristicWeight * heuristic, neighbour});
        }
    }

    if (!reached) {
        return {pending.empty() ? PathStatus::noPath : PathStatus::budgetExceeded,
                {},
                pending.empty() ? "no connected surface route"
                                : "surface expansion budget exhausted"};
    }

    std::vector<std::size_t> chain;
    for (std::size_t patch = projectedGoal.patch; patch != invalidPatchIndex;
         patch = records[patch].parent) {
        chain.push_back(patch);
    }
    std::reverse(chain.begin(), chain.end());

    Path path;
    path.expandedNodes = expanded;
    path.volumeRevision = graph.revision;
    appendUniqueSurfacePoint(path, projectedStart.point);
    for (const std::size_t patch : chain)
        appendUniqueSurfacePoint(path, graph.patches[patch].center);
    appendUniqueSurfacePoint(path, projectedGoal.point);
    path.cost = pathLength(path);
    for (std::size_t index = 1; index < chain.size(); ++index) {
        path.cost += graph.settings.normalChangeCost
                         * surfaceNormalAngle(graph.patches[chain[index - 1]].normal,
                                              graph.patches[chain[index]].normal)
                     + options.traversal.fixedTraversalCost;
    }

    return {PathStatus::success, std::move(path), {}};
}

} // namespace beyond_the_stars::surface_detail
