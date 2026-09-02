#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/raycasting/navigation_multi_chunk_raycaster.h>

namespace beyond_the_stars {

/// Finite world-space cone used for broad visibility/occupancy sampling.
struct Cone {
    Vec3 origin{};
    Vec3 direction{1.0F, 0.0F, 0.0F};
    float length{1.0F};
    float halfAngleRadians{0.5F};
};

/// Occupied voxel qualified by its owning volume.
struct ConeVoxel {
    VolumeId volume{};
    Int3 voxel{};
};

/// Bounded occupied-cell result for one volume.
struct ConeCastResult {
    std::vector<Int3> occupiedVoxels;
    std::size_t testedVoxelCount{};
    bool truncated{};
};

/// Bounded occupied-cell result across multiple volumes.
struct MultiChunkConeCastResult {
    std::vector<ConeVoxel> occupiedVoxels;
    std::size_t testedVoxelCount{};
    bool truncated{};
};

/// Enumerates occupied voxels intersecting @p cone, up to @p maximumResults.
[[nodiscard]] ConeCastResult
castCone(const Volume& volume,
         const Cone& cone,
         std::size_t maximumResults =
             static_cast<std::size_t>(configuration::defaults::volume::query::maximumConeResults));

/// Cone occupancy enumeration across multiple navigation volumes.
class NavigationMultiChunkConeCaster final {
public:
    /// Casts @p cone through all supplied volumes with deterministic deduplication.
    [[nodiscard]] static MultiChunkConeCastResult
    cast(std::span<const std::shared_ptr<Volume>> volumes,
         const Cone& cone,
         std::size_t maximumResults =
             static_cast<std::size_t>(configuration::defaults::volume::query::maximumConeResults));
};

} // namespace beyond_the_stars
