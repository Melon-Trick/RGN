#include "../Search/Nav3DSearchInternal.h"
#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DVolumePathfinder.h>

namespace beyond_the_stars {

PathResult Nav3DVolumePathfinder::find(const Volume& volume, Vec3 start, Vec3 goal,
                                       const QueryOptions& options) const {
    using namespace pathfinding_detail;
    if (!validQuery(start, goal, options))
        return {PathStatus::invalidRequest, {}, "invalid path query"};

    const auto startVoxel = volume.closestFree(start, options.agentRadius,
                                               options.maximumExpandedNodes);
    const auto goalVoxel = volume.closestFree(goal, options.agentRadius,
                                              options.maximumExpandedNodes);
    if (!startVoxel || !goalVoxel)
        return {PathStatus::noPath, {}, "start or goal has no reachable free voxel"};

    const SearchRequest request{volume, start, goal, options, *startVoxel, *goalVoxel,
                                volume.revision()};
    if (*startVoxel == *goalVoxel) return trivialPath(request);

    switch (options.algorithm) {
    case SearchAlgorithm::aStar: return runAStar(request);
    case SearchAlgorithm::thetaStar: return runThetaStar(request);
    case SearchAlgorithm::lazyThetaStar: return runLazyThetaStar(request);
    }
    return {PathStatus::invalidRequest, {}, "unknown search algorithm"};
}

} // namespace beyond_the_stars
