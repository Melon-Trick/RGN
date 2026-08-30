#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/path_query_engine.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/search/hierarchy_corridor.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_reconstruction.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_strategy.h>
#include <beyond_the_stars/navigation/volume/volume.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult executePathQuery(const Volume& volume,
                            Vec3 start,
                            Vec3 goal,
                            const QueryOptions& options,
                            SearchAlgorithm algorithm) {
    if (!validPathQuery(start, goal, options))
        return {PathStatus::invalidRequest, {}, "invalid path query"};
    if (const auto stop = queryInterruption(options))
        return *stop;

    const auto startVoxel = volume.closestFree(
        start, options.traversal.agentRadius, options.search.maximumExpandedNodes);
    const auto goalVoxel = volume.closestFree(
        goal, options.traversal.agentRadius, options.search.maximumExpandedNodes);
    if (!startVoxel || !goalVoxel)
        return {PathStatus::noPath, {}, "start or goal has no reachable free voxel"};

    HierarchyCorridor corridor = buildHierarchyCorridor(volume, *startVoxel, *goalVoxel, options);
    if (const auto stop = queryInterruption(options))
        return *stop;

    const PreparedPathQuery request{volume,
                                    start,
                                    goal,
                                    options,
                                    *startVoxel,
                                    *goalVoxel,
                                    volume.revision(),
                                    corridor.active() ? &corridor : nullptr};
    if (*startVoxel == *goalVoxel)
        return buildTrivialPath(request);

    PathResult result = executeSearch(request, algorithm);
    if (request.corridor && result.status == PathStatus::noPath) {
        const PreparedPathQuery fallback{
            volume, start, goal, options, *startVoxel, *goalVoxel, request.revision, nullptr};
        result = executeSearch(fallback, algorithm);
        if (result) {
            result.path.hierarchyLayer = corridor.layer;
            result.path.hierarchyExpandedNodes = corridor.expandedNodes;
            result.path.hierarchyFallback = true;
        }
    }
    return result;
}

} // namespace beyond_the_stars::pathfinding_detail
