#pragma once
#include <beyond_the_stars/world/streaming/navigation_chunk_builder.h>

#include <functional>

namespace beyond_the_stars {
/// Fluent configuration passed to native operations without a terminal build call.
class ChunkBuildSetup final {
public:
    ChunkBuildSetup& maximumConnectionGap(float value) {
        value_.maximumConnectionGap = value;
        return *this;
    }
    ChunkBuildSetup& maximumBoundaryVoxelsPerChunk(std::size_t value) {
        value_.maximumBoundaryVoxelsPerChunk = value;
        return *this;
    }
    ChunkBuildSetup& maximumNeighboursPerVoxel(std::size_t value) {
        value_.maximumNeighboursPerVoxel = value;
        return *this;
    }
    ChunkBuildSetup& workerCount(std::size_t value) {
        value_.workerCount = value;
        return *this;
    }
    [[nodiscard]] NavigationChunkBuildSettings settings() const {
        return value_;
    }

private:
    NavigationChunkBuildSettings value_{};
};
/// Configures native settings; the consuming operation performs validation.
[[nodiscard]] inline NavigationChunkBuildSettings
chunkBuildSettings(const std::function<void(ChunkBuildSetup&)>& configure = {}) {
    ChunkBuildSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
/// Fluent configuration passed to native operations without a terminal build call.
class ChunkLimitsSetup final {
public:
    ChunkLimitsSetup& maximumVolumes(std::size_t value) {
        value_.maximumVolumes = value;
        return *this;
    }
    ChunkLimitsSetup& maximumBoundaryVoxels(std::size_t value) {
        value_.maximumBoundaryVoxels = value;
        return *this;
    }
    ChunkLimitsSetup& maximumAdjacencyEntries(std::size_t value) {
        value_.maximumAdjacencyEntries = value;
        return *this;
    }
    ChunkLimitsSetup& maximumVoxelCount(std::uint64_t value) {
        value_.volumeLimits.maximumVoxelCount = value;
        return *this;
    }
    ChunkLimitsSetup& maximumOccupiedVoxelCount(std::uint64_t value) {
        value_.volumeLimits.maximumOccupiedVoxelCount = value;
        return *this;
    }
    [[nodiscard]] NavigationChunkLimits settings() const {
        return value_;
    }

private:
    NavigationChunkLimits value_{};
};
/// Configures native settings; the consuming operation performs validation.
[[nodiscard]] inline NavigationChunkLimits
chunkLimits(const std::function<void(ChunkLimitsSetup&)>& configure = {}) {
    ChunkLimitsSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
