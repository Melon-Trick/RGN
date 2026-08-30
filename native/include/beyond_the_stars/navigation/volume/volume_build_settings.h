#pragma once

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars {

/// Resolution, padding and hard allocation budgets for one sparse navigation volume.
struct VolumeBuildSettings {
    /// Cubic voxel edge length in world units; must be finite and positive.
    float voxelSize{1.0F};
    /// Outward geometry dilation before voxelization, in world units.
    float obstaclePadding{};
    /// Hard maximum represented voxels, protecting against malformed/oversized bounds.
    std::uint64_t maximumVoxelCount{16'777'216ULL};
    /// Maximum voxels eligible for eagerly propagated distance-field storage.
    std::uint64_t maximumPropagatedDistanceFieldVoxelCount{1'048'576ULL};
    /// Distance-field propagation clamp in world units.
    float maximumPropagatedDistance{8.0F};
};

/// Defensive limits applied while reading an untrusted volume archive.
struct VolumeArchiveLimits {
    /// Largest decoded volume grid accepted from an archive.
    std::uint64_t maximumVoxelCount{67'108'864ULL};
    /// Largest decoded occupied-voxel list accepted from an archive.
    std::uint64_t maximumOccupiedVoxelCount{16'777'216ULL};
};

/// Controls automatic spatial partitioning and staged parallel builds.
struct PartitionedVolumeBuildSettings {
    /// Per-partition volume construction settings.
    VolumeBuildSettings volume{};
    /// Limits inherited by serialized/deserialized partition artifacts.
    VolumeArchiveLimits archive{};
    /// Hard total partition count.
    std::size_t maximumRegions{10'000};
    /// Enables portal/adjacency simplification between neighbouring partitions.
    bool enableAdjacencyOptimization{true};
    /// Maximum world-space separation considered adjacent; zero derives from voxel size.
    float chunkAdjacencyThreshold{};
    /// Splits oversized source bounds automatically.
    bool enableAutomaticVolumePartitioning{true};
    /// Maximum partition volume in cubic world units before splitting.
    float maximumVolumePartitionSize{250'000.0F};
    /// Hard split count along any single axis.
    std::uint32_t maximumSubVolumesPerAxis{8};
    /// Biases splitting toward similar axis lengths to improve query locality.
    bool preferCubePartitions{true};
    /// Maximum concurrent partition construction jobs.
    std::uint32_t maximumParallelVolumeBuilds{4};

    /// Validates finite resolutions/thresholds and nonzero partition/work budgets.
    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars
