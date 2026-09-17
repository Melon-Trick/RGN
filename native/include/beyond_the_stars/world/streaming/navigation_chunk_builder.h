#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/streaming/navigation_chunk.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Parallelism, adjacency and allocation budgets for offline chunk preparation.
struct NavigationChunkBuildSettings {
    /// Hard upper bound preventing accidental unbounded worker creation.
    static constexpr std::size_t maximumWorkerCount{256};

    float maximumConnectionGap{configuration::defaults::volume::chunkBuild::maximumConnectionGap};
    std::size_t maximumBoundaryVoxelsPerChunk{
        configuration::defaults::volume::chunkBuild::maximumBoundaryVoxelsPerChunk};
    std::size_t maximumNeighboursPerVoxel{
        configuration::defaults::volume::chunkBuild::maximumNeighboursPerVoxel};
    /// Zero selects workload-aware, bounded hardware concurrency.
    std::size_t workerCount{configuration::defaults::volume::chunkBuild::workerCount};

    [[nodiscard]] bool valid() const noexcept;
};

/// Deterministic work and publication counters from chunk preparation.
struct NavigationChunkBuildStats {
    /// Resulting world size; evaluated/rebuilt/reused fields describe incremental work.
    std::size_t chunks{};
    std::size_t chunksEvaluated{};
    std::size_t chunksRebuilt{};
    std::size_t chunksReused{};
    std::size_t volumes{};
    std::size_t boundaryVoxels{};
    std::size_t connections{};
    std::size_t spatialBuckets{};
    std::size_t candidatePairsTested{};
    std::size_t workersUsed{};
};

/// Replacement chunk targeting an index in a previously prepared generation.
struct NavigationChunkReplacement {
    std::size_t index{};
    std::shared_ptr<NavigationChunk> chunk;
};

/// Prepared chunk generation, work counters and failure message.
struct NavigationChunkBuildResult {
    std::vector<std::shared_ptr<NavigationChunk>> chunks;
    NavigationChunkBuildStats stats{};
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return message.empty() && !chunks.empty();
    }
};

/// Offline composition boundary between volume generation and runtime streaming.
/// All work happens on copies: failed builds never modify their inputs.
///
/// @par Strategy and invariants
/// Preparation computes only boundary candidates and publishes shared immutable chunks. Incremental
/// preparation rebuilds replacements plus their old/new neighbours; all unrelated chunks retain
/// identity and ownership. Boundary connections are deterministic for an identical input order.
///
/// @par Resource and failure policy
/// Worker, boundary and neighbour limits bound peak scratch memory and candidate work. Workers use
/// local state followed by a deterministic merge. Failure returns no partially prepared generation.
class NavigationChunkBuilder final {
public:
    /// Converts partitioned volume build output into one multi-volume chunk.
    [[nodiscard]] static std::shared_ptr<NavigationChunk>
    fromPartitions(const PartitionedVolumeBuildResult& partitions);

    [[nodiscard]] static NavigationChunkBuildResult
    prepare(std::span<const std::shared_ptr<NavigationChunk>> chunks,
            const NavigationChunkBuildSettings& settings = {});

    /// Rebuilds changed chunks and their old/new geometric neighbours.
    /// Chunks outside that local set retain their original shared ownership.
    [[nodiscard]] static NavigationChunkBuildResult
    prepareIncremental(std::span<const std::shared_ptr<NavigationChunk>> preparedChunks,
                       std::span<const NavigationChunkReplacement> replacements,
                       const NavigationChunkBuildSettings& settings = {});
};

} // namespace beyond_the_stars
