#pragma once

#include <BeyondTheStars/Nav3D/Nav3DData.h>

#include <cstddef>
#include <optional>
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

class Raycaster final {
public:
    [[nodiscard]] static RaycastHit trace(const Volume& volume, Vec3 start, Vec3 end,
                                          float radius = 0.0F, bool collectTraversal = false);
    [[nodiscard]] static bool lineOfSight(const Volume& volume, Vec3 start, Vec3 end,
                                          float radius = 0.0F) {
        return !trace(volume, start, end, radius, false).blocked;
    }
};

struct Cone {
    Vec3 origin{};
    Vec3 direction{1.0F, 0.0F, 0.0F};
    float length{1.0F};
    float halfAngleRadians{0.5F};
};

struct ConeCastResult {
    std::vector<Int3> occupiedVoxels;
    std::size_t testedVoxelCount{};
    bool truncated{};
};

[[nodiscard]] ConeCastResult castCone(const Volume& volume, const Cone& cone,
                                      std::size_t maximumResults = 100'000);

} // namespace beyond_the_stars
