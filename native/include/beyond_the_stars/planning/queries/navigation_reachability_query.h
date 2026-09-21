#pragma once

#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>

#include <optional>
#include <vector>

namespace beyond_the_stars {

class Volume;

/// Navigable sample paired with path rather than Euclidean distance.
struct ReachableNavigationPoint {
    Vec3 position{};
    float pathLength{};
};

/// Higher-level spatial queries whose acceptance requires actual connectivity.
class NavigationReachabilityQuery final {
public:
    /// Samples up to @p count random points reachable from @p origin.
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
    /// Geometric samples, including endpoints. Throws std::length_error if the output quota
    /// cannot admit the complete result. Does not certify actions or swept-body clearance.
    [[nodiscard]] static std::vector<Vec3>
    samplePath(const Path& path, float spacing, std::size_t maximumSamples);
};

} // namespace beyond_the_stars
