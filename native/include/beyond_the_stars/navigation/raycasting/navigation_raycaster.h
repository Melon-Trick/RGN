#pragma once

#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <vector>

namespace beyond_the_stars {

struct RaycastHit {
    bool blocked{};
    float fraction{1.0F};
    Vec3 position{};
    Vec3 normal{};
    Int3 voxel{};
    std::size_t visitedVoxelCount{};
    std::vector<Int3> traversal;
};

class NavigationRaycaster final {
public:
    [[nodiscard]] static RaycastHit trace(const Volume& volume,
                                          Vec3 start,
                                          Vec3 end,
                                          float radius = 0.0F,
                                          bool collectTraversal = false);
    [[nodiscard]] static bool
    lineOfSight(const Volume& volume, Vec3 start, Vec3 end, float radius = 0.0F) {
        return !trace(volume, start, end, radius, false).blocked;
    }
};

using Raycaster = NavigationRaycaster;

} // namespace beyond_the_stars
