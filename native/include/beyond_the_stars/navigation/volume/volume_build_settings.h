#pragma once

#include <cstddef>
#include <cstdint>

namespace beyond_the_stars {

struct VolumeBuildSettings {
    float voxelSize{1.0F};
    float obstaclePadding{};
    std::uint64_t maximumVoxelCount{16'777'216ULL};
    std::uint64_t maximumPropagatedDistanceFieldVoxelCount{1'048'576ULL};
    float maximumPropagatedDistance{8.0F};
};

struct VolumeArchiveLimits {
    std::uint64_t maximumVoxelCount{67'108'864ULL};
    std::uint64_t maximumOccupiedVoxelCount{16'777'216ULL};
};

struct PartitionedVolumeBuildSettings {
    VolumeBuildSettings volume{};
    VolumeArchiveLimits archive{};
    std::size_t maximumRegions{10'000};
    bool enableAdjacencyOptimization{true};
    float chunkAdjacencyThreshold{};
    bool enableAutomaticVolumePartitioning{true};
    float maximumVolumePartitionSize{250'000.0F};
    std::uint32_t maximumSubVolumesPerAxis{8};
    bool preferCubePartitions{true};
    std::uint32_t maximumParallelVolumeBuilds{4};

    [[nodiscard]] bool valid() const noexcept;
};

} // namespace beyond_the_stars
