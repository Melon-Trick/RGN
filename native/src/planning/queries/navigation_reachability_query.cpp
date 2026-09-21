#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/queries/navigation_reachability_query.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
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
        if (path.status == PathStatus::success)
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
    return path.status == PathStatus::success ? std::optional{path.path.length} : std::nullopt;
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
    return samplePath(path, spacing, std::vector<Vec3>{}.max_size());
}

std::vector<Vec3> NavigationReachabilityQuery::samplePath(const Path& path,
                                                          float spacing,
                                                          std::size_t maximumSamples) {
    std::vector<Vec3> result;
    if (path.points.empty() || !std::isfinite(spacing) || spacing <= 0.0F)
        return result;
    auto segmentLength = [](Vec3 start, Vec3 end) {
        const long double x = static_cast<long double>(end.x) - static_cast<long double>(start.x);
        const long double y = static_cast<long double>(end.y) - static_cast<long double>(start.y);
        const long double z = static_cast<long double>(end.z) - static_cast<long double>(start.z);
        return std::sqrt(x * x + y * y + z * z);
    };
    long double total{};
    for (std::size_t i = 0; i < path.points.size(); ++i) {
        if (!path.points[i].position.finite())
            return result;
        if (i)
            total += segmentLength(path.points[i - 1].position, path.points[i].position);
    }
    const auto step = static_cast<long double>(spacing);
    const long double required = std::ceil(total / step) + 1;
    if (required > static_cast<long double>(maximumSamples)
        || required > static_cast<long double>(result.max_size()))
        throw std::length_error("path sampling output quota exceeded");
    auto append = [&](Vec3 point) {
        if (result.size() >= maximumSamples)
            throw std::length_error("path sampling output quota exceeded");
        result.push_back(point);
    };
    append(path.points.front().position);
    long double carried{};
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        const Vec3 start = path.points[index - 1].position;
        const Vec3 end = path.points[index].position;
        const long double segment = segmentLength(start, end);
        long double traversed{};
        // Advance in arc distance, not in rounded world-space coordinates. A valid step can
        // be smaller than one representable coordinate unit far from the origin.
        const auto count = static_cast<std::size_t>(std::floor((carried + segment) / step));
        for (std::size_t i = 0; i < count && segment > 0; ++i) {
            const long double next = step - carried + static_cast<long double>(i) * step;
            const auto ratio = next / segment;
            auto interpolate = [&](float a, float b) {
                return static_cast<float>(
                    static_cast<long double>(a)
                    + (static_cast<long double>(b) - static_cast<long double>(a)) * ratio);
            };
            append({interpolate(start.x, end.x),
                    interpolate(start.y, end.y),
                    interpolate(start.z, end.z)});
            traversed = next;
        }
        carried = traversed > 0 ? segment - traversed : carried + segment;
    }
    if (result.back() != path.points.back().position)
        append(path.points.back().position);
    return result;
}

} // namespace beyond_the_stars
