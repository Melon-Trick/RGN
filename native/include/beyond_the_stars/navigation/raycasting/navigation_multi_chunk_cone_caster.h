#pragma once

#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>

namespace beyond_the_stars {

struct Cone {
    Vec3 origin{};
    Vec3 direction{1.0F, 0.0F, 0.0F};
    float length{1.0F};
    float halfAngleRadians{0.5F};
};

struct ConeVoxel {
    VolumeId volume{};
    Int3 voxel{};
};

struct ConeCastResult {
    std::vector<Int3> occupiedVoxels;
    std::size_t testedVoxelCount{};
    bool truncated{};
};

struct MultiChunkConeCastResult {
    std::vector<ConeVoxel> occupiedVoxels;
    std::size_t testedVoxelCount{};
    bool truncated{};
};

[[nodiscard]] ConeCastResult castCone(
    const Volume& volume, const Cone& cone,
    std::size_t maximumResults = 100'000);

class NavigationMultiChunkConeCaster final {
public:
    [[nodiscard]] static MultiChunkConeCastResult cast(
        std::span<const std::shared_ptr<Volume>> volumes, const Cone& cone,
        std::size_t maximumResults = 100'000);
};

} // namespace beyond_the_stars
