#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/planning/search/hierarchy_corridor.h>
#include <beyond_the_stars/planning/search/path_reconstruction.h>
#include <beyond_the_stars/planning/search/search_context.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace beyond_the_stars::pathfinding_detail {
namespace {
void restoreEndpoint(
    Path& path, const PreparedPathQuery& query, Vec3 requested, Int3 projected, bool first) {
    const auto voxel = query.volume.worldToVoxel(requested);
    if (!voxel || *voxel != projected
        || !query.volume.traversable(projected, query.options.traversal.agentRadius))
        return;
    const auto endpoint = first ? std::size_t{0} : path.points.size() - 1;
    const auto connects = [&](Vec3 adjacent) {
        return NavigationPathPostProcessor::evaluateSegment(query.volume,
                                                            first ? requested : adjacent,
                                                            first ? adjacent : requested,
                                                            query.options)
            .valid;
    };
    if (path.points.size() == 1 || connects(path.points[first ? 1 : endpoint - 1].position)) {
        path.points[endpoint].position = requested;
    } else if (connects(path.points[endpoint].position)) {
        // A direct replacement may cut a corner. Keep the searched voxel-center turn
        // and certify the final connector instead of silently moving the host's target.
        path.points.insert(first ? path.points.begin() : path.points.end(),
                           {requested, query.volume.id(), projected});
    }
}
} // namespace

PathResult buildTrivialPath(const PreparedPathQuery& query) {
    const auto requestedStartVoxel = query.volume.worldToVoxel(query.requestedStart);
    const auto requestedGoalVoxel = query.volume.worldToVoxel(query.requestedGoal);
    const Vec3 safeStart =
        requestedStartVoxel && *requestedStartVoxel == query.start
                && query.volume.traversable(query.start, query.options.traversal.agentRadius)
            ? query.requestedStart
            : query.volume.voxelCenter(query.start);
    const Vec3 safeGoal =
        requestedGoalVoxel && *requestedGoalVoxel == query.goal
                && query.volume.traversable(query.goal, query.options.traversal.agentRadius)
            ? query.requestedGoal
            : query.volume.voxelCenter(query.goal);

    Path path;
    path.points = {{safeStart, query.volume.id(), query.start},
                   {safeGoal, query.volume.id(), query.goal}};
    path.cost = distance(safeStart, safeGoal);
    path.volumeRevision = query.revision;
    path.volumeRevisions = {{query.volume.id(), query.revision}};
    if (query.corridor) {
        path.hierarchyLayer = query.corridor->layer;
        path.hierarchyExpandedNodes = query.corridor->expandedNodes;
    }
    if (!NavigationPathPostProcessor::process(path, query.volume, query.options))
        return {
            PathStatus::noPath, {}, "path post-processing could not preserve query constraints"};
    path.cost = path.length;
    if (query.options.policies.generic) {
        query_detail::QueryPolicyInvocation policy(query.options.policies.generic.get());
        path.cost = policy.evaluate({navigation_domains::volume,
                                     query.volume.id(),
                                     query.revision,
                                     0,
                                     0,
                                     safeStart,
                                     safeGoal},
                                    QueryPolicyOperation::traversalCost,
                                    path.length);
    }
    return {PathStatus::success, std::move(path), {}};
}

PathResult buildSearchResult(const PreparedPathQuery& query, SearchContext&& context) {
    const bool budgetExceeded =
        !context.reachedGoal && !context.frontier.empty()
        && context.expandedNodes >= query.options.search.maximumExpandedNodes;
    if (!context.reachedGoal && !query.options.search.allowPartial) {
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath,
                {},
                budgetExceeded ? "explicit expansion budget exhausted" : "open set exhausted"};
    }
    if (!context.reachedGoal && context.bestCoordinate == query.start) {
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath,
                {},
                "no progress toward goal"};
    }

    const auto terminal = context.records.find(context.bestCoordinate);
    if (terminal == context.records.end() || !std::isfinite(terminal->second.pathCost))
        return {PathStatus::noPath, {}, "missing terminal search cost"};
    const float searchCost = terminal->second.pathCost;

    foundation_detail::BudgetVector<Int3> reversed(query.scratch);
    foundation_detail::BudgetSet<Int3, Int3Hash> visited(query.scratch);
    Int3 cursor = context.bestCoordinate;
    while (true) {
        if (!visited.insert(cursor).second)
            return {PathStatus::noPath, {}, "cycle detected during reconstruction"};
        reversed.push_back(cursor);
        if (cursor == query.start)
            break;
        const auto record = context.records.find(cursor);
        if (record == context.records.end() || !record->second.hasParent)
            return {PathStatus::noPath, {}, "broken parent chain"};
        cursor = record->second.parent;
    }
    std::reverse(reversed.begin(), reversed.end());

    Path path;
    path.expandedNodes = context.expandedNodes;
    path.lineOfSightChecks = context.lineOfSightChecks;
    path.volumeRevision = query.revision;
    path.volumeRevisions = {{query.volume.id(), query.revision}};
    if (query.corridor) {
        path.hierarchyLayer = query.corridor->layer;
        path.hierarchyExpandedNodes = query.corridor->expandedNodes;
    }
    path.points.reserve(reversed.size());
    for (const Int3 coordinate : reversed)
        path.points.push_back(
            {query.volume.voxelCenter(coordinate), query.volume.id(), coordinate});

    restoreEndpoint(path, query, query.requestedStart, query.start, true);
    if (context.reachedGoal)
        restoreEndpoint(path, query, query.requestedGoal, context.bestCoordinate, false);

    const bool hasTraversalPolicy = query.options.policies.queryFilter
                                    || query.options.policies.traversalCostCalculator
                                    || query.options.traversal.fixedTraversalCost > 0.0F
                                    || query.options.traversal.clearanceWeight > 0.0F
                                    || query.options.traversal.slopeWeight > 0.0F;
    if (!NavigationPathPostProcessor::process(path, query.volume, query.options))
        return {
            PathStatus::noPath, {}, "path post-processing could not preserve query constraints"};
    if (query.volume.revision() != query.revision)
        return {PathStatus::staleVolume, {}, "volume changed while finalizing path"};

    path.length = pathLength(path);
    path.cost = hasTraversalPolicy ? searchCost : path.length;
    return {context.reachedGoal ? PathStatus::success : PathStatus::partial,
            std::move(path),
            context.reachedGoal ? "" : "partial path"};
}

} // namespace beyond_the_stars::pathfinding_detail
