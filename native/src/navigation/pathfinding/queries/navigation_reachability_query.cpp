#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/queries/navigation_reachability_query.h>
#include <beyond_the_stars/navigation/query/navigation_spatial_query.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars {

std::vector<ReachableNavigationPoint>
NavigationReachabilityQuery::randomPoints(const Volume& volume,
                                          Vec3 origin,
                                          Aabb region,
                                          std::size_t count,
                                          const QueryOptions& options,
                                          const NavigationSpatialQuerySettings& settings) {
    std::vector<ReachableNavigationPoint> result;
    if (!origin.finite() || !options.valid() || !settings.valid())
        return result;
    const auto candidates =
        NavigationSpatialQuery::randomNavigable(volume, region, count, settings);
    result.reserve(candidates.size());
    for (const Vec3 candidate : candidates) {
        const auto path = NavigationPlanner::findPath(volume, origin, candidate, options);
        if (path)
            result.push_back({candidate, path.path.length});
    }
    return result;
}

std::optional<float> NavigationReachabilityQuery::pathLength(const Volume& volume,
                                                             Vec3 start,
                                                             Vec3 goal,
                                                             const QueryOptions& options) {
    if (!start.finite() || !goal.finite() || !options.valid())
        return std::nullopt;
    const auto path = NavigationPlanner::findPath(volume, start, goal, options);
    return path ? std::optional{path.path.length} : std::nullopt;
}

std::vector<std::optional<float>> NavigationReachabilityQuery::pathLengths(
    const Volume& volume, Vec3 start, std::span<const Vec3> goals, const QueryOptions& options) {
    std::vector<std::optional<float>> result;
    result.reserve(goals.size());
    for (const Vec3 goal : goals)
        result.push_back(pathLength(volume, start, goal, options));
    return result;
}

std::vector<Vec3> NavigationReachabilityQuery::samplePath(const Path& path, float spacing) {
    std::vector<Vec3> result;
    if (path.points.empty() || !std::isfinite(spacing) || spacing <= 0.0F)
        return result;
    result.push_back(path.points.front().position);
    float carried{};
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        Vec3 start = path.points[index - 1].position;
        const Vec3 end = path.points[index].position;
        float segment = distance(start, end);
        while (carried + segment >= spacing && segment > 1.0e-6F) {
            const float advance = spacing - carried;
            start += (end - start).normalized() * advance;
            result.push_back(start);
            segment = distance(start, end);
            carried = 0.0F;
        }
        carried += segment;
    }
    if (result.back() != path.points.back().position)
        result.push_back(path.points.back().position);
    return result;
}

} // namespace beyond_the_stars
