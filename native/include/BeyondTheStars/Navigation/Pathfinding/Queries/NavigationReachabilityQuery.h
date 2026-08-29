#pragma once

#include <BeyondTheStars/Navigation/Query/NavigationSpatialQuery.h>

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
    [[nodiscard]] static std::vector<ReachableNavigationPoint> randomPoints(
        const Volume& volume, Vec3 origin, Aabb region, std::size_t count,
        const QueryOptions& options = {},
        const NavigationSpatialQuerySettings& settings = {});
    [[nodiscard]] static std::optional<float> pathLength(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {});
};

} // namespace beyond_the_stars
