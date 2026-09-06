#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars {

/// Resolution, padding and hard allocation budgets for one sparse navigation volume.
struct VolumeBuildSettings {
    /// Cubic voxel edge length in world units; must be finite and positive.
    float voxelSize{configuration::defaults::volume::build::voxelSize};
    /// Outward geometry dilation before voxelization, in world units.
    float obstaclePadding{configuration::defaults::volume::build::obstaclePadding};
    /// Hard maximum represented voxels, protecting against malformed/oversized bounds.
    std::uint64_t maximumVoxelCount{configuration::defaults::volume::build::maximumVoxelCount};
    /// Maximum voxels eligible for eagerly propagated distance-field storage.
    std::uint64_t maximumPropagatedDistanceFieldVoxelCount{
        configuration::defaults::volume::build::maximumDistanceFieldVoxelCount};
    /// Distance-field propagation clamp in world units.
    float maximumPropagatedDistance{
        configuration::defaults::volume::build::maximumPropagatedDistance};
};

/// Defensive limits applied while reading an untrusted volume archive.
struct VolumeArchiveLimits {
    /// Largest decoded volume grid accepted from an archive.
    std::uint64_t maximumVoxelCount{configuration::defaults::volume::archive::maximumVoxelCount};
    /// Largest decoded occupied-voxel list accepted from an archive.
    std::uint64_t maximumOccupiedVoxelCount{
        configuration::defaults::volume::archive::maximumOccupiedVoxelCount};
};

/// Controls automatic spatial partitioning and staged parallel builds.
struct PartitionedVolumeBuildSettings {
    /// Per-partition volume construction settings.
    VolumeBuildSettings volume{};
    /// Limits inherited by serialized/deserialized partition artifacts.
    VolumeArchiveLimits archive{};
    /// Hard total partition count.
    std::size_t maximumRegions{
        static_cast<std::size_t>(configuration::defaults::volume::partition::maximumRegions)};
    /// Enables portal/adjacency simplification between neighbouring partitions.
    bool enableAdjacencyOptimization{true};
    /// Maximum world-space separation considered adjacent; zero derives from voxel size.
    float chunkAdjacencyThreshold{};
    /// Splits oversized source bounds automatically.
    bool enableAutomaticVolumePartitioning{true};
    /// Maximum partition volume in cubic world units before splitting.
    float maximumVolumePartitionSize{configuration::defaults::volume::partition::maximumVolumeSize};
    /// Hard split count along any single axis.
    std::uint32_t maximumSubVolumesPerAxis{static_cast<std::uint32_t>(
        configuration::defaults::volume::partition::maximumSubVolumesPerAxis)};
    /// Biases splitting toward similar axis lengths to improve query locality.
    bool preferCubePartitions{true};
    /// Maximum concurrent partition construction jobs.
    std::uint32_t maximumParallelVolumeBuilds{static_cast<std::uint32_t>(
        configuration::defaults::volume::partition::maximumParallelBuilds)};

    /// Validates finite resolutions/thresholds and nonzero partition/work budgets.
    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars
