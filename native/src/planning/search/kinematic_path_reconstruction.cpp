#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/planning/search/hierarchy_corridor.h>
#include <beyond_the_stars/planning/search/kinematic_path_reconstruction.h>
#include <beyond_the_stars/planning/search/kinematic_search_context.h>
#include <beyond_the_stars/planning/search/kinematic_state.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace beyond_the_stars::pathfinding_detail {

PathResult buildKinematicSearchResult(const PreparedPathQuery& query,
                                      KinematicSearchContext&& context) {
    const bool budgetExceeded =
        !context.reachedGoal && !context.frontier.empty()
        && context.expandedNodes >= query.options.search.maximumExpandedNodes;
    if (!context.reachedGoal && !query.options.search.allowPartial) {
        return {budgetExceeded ? PathStatus::budgetExceeded : PathStatus::noPath,
                {},
                budgetExceeded ? "kinematic expansion budget exhausted"
                               : "kinematic state lattice exhausted"};
    }
    if (!context.reachedGoal && context.bestState == context.start)
        return {PathStatus::noPath, {}, "kinematic search made no progress"};

    const auto terminal = context.records.find(context.bestState);
    if (terminal == context.records.end() || !std::isfinite(terminal->second.pathCost))
        return {PathStatus::noPath, {}, "missing terminal kinematic cost"};
    const float searchCost = terminal->second.pathCost;

    foundation_detail::BudgetVector<KinematicState> reversed(query.scratch);
    foundation_detail::BudgetSet<KinematicState, KinematicStateHash> visited(query.scratch);
    for (KinematicState cursor = context.bestState;;) {
        if (!visited.insert(cursor).second)
            return {PathStatus::noPath, {}, "cycle in kinematic path"};
        reversed.push_back(cursor);
        if (cursor == context.start)
            break;
        const auto record = context.records.find(cursor);
        if (record == context.records.end() || !record->second.hasParent)
            return {PathStatus::noPath, {}, "broken kinematic parent chain"};
        cursor = record->second.parent;
    }
    std::reverse(reversed.begin(), reversed.end());

    Path path;
    path.expandedNodes = context.expandedNodes;
    path.volumeRevision = query.revision;
    path.volumeRevisions = {{query.volume.id(), query.revision}};
    path.cost = searchCost;
    if (query.corridor) {
        path.hierarchyLayer = query.corridor->layer;
        path.hierarchyExpandedNodes = query.corridor->expandedNodes;
    }
    path.points.reserve(reversed.size());
    for (const KinematicState& state : reversed) {
        PathPoint point{
            query.volume.voxelCenter(state.coordinate), query.volume.id(), state.coordinate};
        point.facingDirection = directionForHeading(state.heading);
        path.points.push_back(point);
    }

    QueryOptions postProcess = query.options;
    postProcess.postProcessing.shortcutPath = false;
    postProcess.postProcessing.smoothingSubdivisions = 0;
    if (!NavigationPathPostProcessor::process(path, query.volume, postProcess))
        return {PathStatus::noPath, {}, "kinematic trajectory validation failed"};
    for (std::size_t index = 0; index < path.points.size(); ++index)
        path.points[index].facingDirection = directionForHeading(reversed[index].heading);
    path.cost = searchCost;
    return {context.reachedGoal ? PathStatus::success : PathStatus::partial,
            std::move(path),
            context.reachedGoal ? "" : "partial kinematic path"};
}

} // namespace beyond_the_stars::pathfinding_detail
