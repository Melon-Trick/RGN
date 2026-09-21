#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/raycasting/navigation_multi_chunk_raycaster.h>

namespace beyond_the_stars {

/// Finite world-space cone used for broad visibility/occupancy sampling.
struct Cone {
    Vec3 origin{};
    Vec3 direction{1.0F, 0.0F, 0.0F};
    float length{configuration::defaults::volume::query::coneLength};
    float halfAngleRadians{configuration::defaults::volume::query::coneHalfAngleRadians};
};

/// Cone geometry and output quota; this quota does not bound tested occupied cells.
struct ConeCastQuery {
    Cone cone{};
    std::size_t maximumResults{
        static_cast<std::size_t>(configuration::defaults::volume::query::maximumConeResults)};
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

[[nodiscard]] inline ConeCastResult castCone(const Volume& volume, const ConeCastQuery& query) {
    return castCone(volume, query.cone, query.maximumResults);
}

/// Cone occupancy enumeration across multiple navigation volumes.
class NavigationMultiChunkConeCaster final {
public:
    [[nodiscard]] static MultiChunkConeCastResult
    cast(std::span<const std::shared_ptr<Volume>> volumes, const ConeCastQuery& query) {
        return cast(volumes, query.cone, query.maximumResults);
    }
    [[nodiscard]] static MultiChunkConeCastResult
    cast(std::span<const std::shared_ptr<const Volume>> volumes, const ConeCastQuery& query) {
        return cast(volumes, query.cone, query.maximumResults);
    }
    /// Casts @p cone through supplied volumes in order; repeated sources remain repeated.
    [[nodiscard]] static MultiChunkConeCastResult
    cast(std::span<const std::shared_ptr<Volume>> volumes,
         const Cone& cone,
         std::size_t maximumResults =
             static_cast<std::size_t>(configuration::defaults::volume::query::maximumConeResults));
    /// Same enumeration on retained immutable generations, without cloning or casting away const.
    [[nodiscard]] static MultiChunkConeCastResult
    cast(std::span<const std::shared_ptr<const Volume>> volumes,
         const Cone& cone,
         std::size_t maximumResults =
             static_cast<std::size_t>(configuration::defaults::volume::query::maximumConeResults));
};

} // namespace beyond_the_stars
