#pragma once

#include <beyond_the_stars/navigation/query/navigation_spatial_query.h>

#include <optional>
#include <vector>

namespace beyond_the_stars {

class Volume;

struct ReachableNavigationPoint {
    Vec3 position{};
    float pathLength{};
};

class NavigationReachabilityQuery final {
public:
    [[nodiscard]] static std::vector<ReachableNavigationPoint>
    randomPoints(const Volume& volume,
                 Vec3 origin,
                 Aabb region,
                 std::size_t count,
                 const QueryOptions& options = {},
                 const NavigationSpatialQuerySettings& settings = {});
    [[nodiscard]] static std::optional<float>
    pathLength(const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options = {});
    [[nodiscard]] static std::vector<std::optional<float>>
    pathLengths(const Volume& volume,
                Vec3 start,
                std::span<const Vec3> goals,
                const QueryOptions& options = {});
    [[nodiscard]] static std::vector<Vec3> samplePath(const Path& path, float spacing);
};

} // namespace beyond_the_stars
