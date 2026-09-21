#pragma once

#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <vector>

namespace beyond_the_stars {

/// Complete segment query; coordinates belong to the queried volumes' shared frame.
struct RaycastQuery {
    Vec3 start{};
    Vec3 end{};
    float radius{};
    bool collectTraversal{};
};

/// First-hit and optional traversal data from a swept segment query.
struct RaycastHit {
    bool blocked{};
    float fraction{1.0F};
    Vec3 position{};
    Vec3 normal{};
    Int3 voxel{};
    std::size_t visitedVoxelCount{};
    std::vector<Int3> traversal;
};

/// Exact voxel traversal and swept-sphere visibility queries in one volume.
class NavigationRaycaster final {
public:
    [[nodiscard]] static RaycastHit trace(const Volume& volume, const RaycastQuery& query) {
        return trace(volume, query.start, query.end, query.radius, query.collectTraversal);
    }
    /// Traces @p start to @p end and returns the first occupied/clearance collision.
    [[nodiscard]] static RaycastHit trace(const Volume& volume,
                                          Vec3 start,
                                          Vec3 end,
                                          float radius = 0.0F,
                                          bool collectTraversal = false);
    [[nodiscard]] static bool
    lineOfSight(const Volume& volume, const Vec3 start, const Vec3 end, const float radius = 0.0F) {
        return !trace(volume, start, end, radius, false).blocked;
    }
};

/// Concise compatibility alias for NavigationRaycaster.
using Raycaster = NavigationRaycaster;

} // namespace beyond_the_stars
