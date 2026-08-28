#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationVolumePathfinder.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/PathQueryEngine.h>

namespace beyond_the_stars {

PathResult NavigationVolumePathfinder::find(const Volume& volume, Vec3 start, Vec3 goal,
                                       const QueryOptions& options) const {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, options.search.algorithm);
}

} // namespace beyond_the_stars
