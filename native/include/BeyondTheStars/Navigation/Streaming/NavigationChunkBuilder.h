#pragma once

#include <BeyondTheStars/Navigation/Streaming/NavigationChunk.h>
#include <BeyondTheStars/Navigation/Volume/VolumeBuilder.h>

#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

struct NavigationChunkBuildSettings {
    float maximumConnectionGap{0.001F};
    std::size_t maximumBoundaryVoxelsPerChunk{1'000'000};
    std::size_t maximumNeighboursPerVoxel{3};

    [[nodiscard]] bool valid() const noexcept;
};

struct NavigationChunkBuildStats {
    std::size_t chunks{};
    std::size_t volumes{};
    std::size_t boundaryVoxels{};
    std::size_t connections{};
    std::size_t spatialBuckets{};
    std::size_t candidatePairsTested{};
};

struct NavigationChunkBuildResult {
    std::vector<std::shared_ptr<NavigationChunk>> chunks;
    NavigationChunkBuildStats stats{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return message.empty() && !chunks.empty();
    }
};

// Offline composition boundary between volume generation and runtime streaming.
// All work happens on copies: failed builds never modify their inputs.
class NavigationChunkBuilder final {
public:
    [[nodiscard]] static std::shared_ptr<NavigationChunk> fromPartitions(
        const PartitionedVolumeBuildResult& partitions);

    [[nodiscard]] static NavigationChunkBuildResult prepare(
        std::span<const std::shared_ptr<NavigationChunk>> chunks,
        const NavigationChunkBuildSettings& settings = {});
};

} // namespace beyond_the_stars
