#include <BeyondTheStars/Navigation/Pathfinding/Queries/NavigationReachabilityQuery.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPlanner.h>
#include <BeyondTheStars/Navigation/Volume/Volume.h>

namespace beyond_the_stars {

std::vector<ReachableNavigationPoint>
NavigationReachabilityQuery::randomPoints(
    const Volume& volume, Vec3 origin, Aabb region, std::size_t count,
    const QueryOptions& options,
    const NavigationSpatialQuerySettings& settings) {
    std::vector<ReachableNavigationPoint> result;
    if (!origin.finite() || !options.valid() || !settings.valid()) return result;
    const auto candidates = NavigationSpatialQuery::randomNavigable(
        volume, region, count, settings);
    result.reserve(candidates.size());
    for (const Vec3 candidate : candidates) {
        const auto path = NavigationPlanner::findPath(
            volume, origin, candidate, options);
        if (path) result.push_back({candidate, path.path.length});
    }
    return result;
}

std::optional<float> NavigationReachabilityQuery::pathLength(
    const Volume& volume, Vec3 start, Vec3 goal,
    const QueryOptions& options) {
    if (!start.finite() || !goal.finite() || !options.valid())
        return std::nullopt;
    const auto path = NavigationPlanner::findPath(volume, start, goal, options);
    return path ? std::optional{path.path.length} : std::nullopt;
}

} // namespace beyond_the_stars
