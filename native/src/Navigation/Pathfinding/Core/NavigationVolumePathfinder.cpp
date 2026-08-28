#include <BeyondTheStars/Navigation/Pathfinding/Search/SearchInternal.h>
#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>

namespace beyond_the_stars {

PathResult NavigationVolumePathfinder::find(const Volume& volume, Vec3 start, Vec3 goal,
                                       const QueryOptions& options) const {
    using namespace pathfinding_detail;
    if (!validQuery(start, goal, options))
        return {PathStatus::invalidRequest, {}, "invalid path query"};
    if (const auto stop = interrupted(options)) return *stop;

    const auto startVoxel = volume.closestFree(start, options.agentRadius,
                                               options.maximumExpandedNodes);
    const auto goalVoxel = volume.closestFree(goal, options.agentRadius,
                                              options.maximumExpandedNodes);
    if (!startVoxel || !goalVoxel)
        return {PathStatus::noPath, {}, "start or goal has no reachable free voxel"};

    HierarchyCorridor corridor = buildHierarchyCorridor(
        volume, *startVoxel, *goalVoxel, options);
    if (const auto stop = interrupted(options)) return *stop;
    const SearchRequest request{volume, start, goal, options, *startVoxel, *goalVoxel,
                                volume.revision(), corridor.active() ? &corridor : nullptr};
    if (*startVoxel == *goalVoxel) return trivialPath(request);

    const auto execute = [&](const SearchRequest& selected) {
        switch (options.algorithm) {
        case SearchAlgorithm::aStar: return runAStar(selected);
        case SearchAlgorithm::thetaStar: return runThetaStar(selected);
        case SearchAlgorithm::lazyThetaStar: return runLazyThetaStar(selected);
        case SearchAlgorithm::kinematicAStar: return runKinematicAStar(selected);
        }
        return PathResult{PathStatus::invalidRequest, {}, "unknown search algorithm"};
    };
    PathResult result = execute(request);
    if (request.corridor && result.status == PathStatus::noPath) {
        const SearchRequest fallback{volume, start, goal, options, *startVoxel, *goalVoxel,
                                     request.revision, nullptr};
        result = execute(fallback);
        if (result) {
            result.path.hierarchyLayer = corridor.layer;
            result.path.hierarchyExpandedNodes = corridor.expandedNodes;
            result.path.hierarchyFallback = true;
        }
    }
    return result;
}

} // namespace beyond_the_stars
