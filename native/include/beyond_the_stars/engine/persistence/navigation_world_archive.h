#pragma once

#include <beyond_the_stars/engine/streaming/navigation_streaming_system.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/streaming/navigation_chunk_builder.h>

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

/// Serializable chunk payload and residency estimate.
struct NavigationWorldChunkRecord {
    NavigationChunkId id{};
    std::size_t estimatedBytes{};
    std::shared_ptr<NavigationChunk> data;

    [[nodiscard]] bool valid() const noexcept;
};

/// Ordered occupied-voxel update targeting one archived chunk.
struct NavigationWorldDelta {
    std::uint64_t sequence{};
    NavigationChunkId chunk{};
    Aabb bounds{};
    std::vector<Int3> occupiedCoordinates;

    [[nodiscard]] bool valid() const noexcept;
};

/// Defensive deserialization limits for untrusted archive input.
struct NavigationWorldArchiveLimits {
    std::size_t maximumArchiveBytes{
        configuration::defaults::volume::worldArchive::maximumArchiveBytes};
    std::size_t maximumChunks{configuration::defaults::volume::worldArchive::maximumChunks};
    std::size_t maximumDeltas{configuration::defaults::volume::worldArchive::maximumDeltas};
    std::size_t maximumDeltaVoxels{
        configuration::defaults::volume::worldArchive::maximumDeltaVoxels};
    NavigationChunkLimits chunkLimits{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Work counters produced while applying queued deltas.
struct NavigationWorldDeltaResult {
    std::size_t deltasApplied{};
    std::size_t volumesTouched{};
    std::size_t voxelsChanged{};
    std::size_t hierarchyNodesTouched{};
};

/// Portable collection of streamable chunks plus ordered incremental edits.
class NavigationWorldArchive final {
public:
    /// Adds one unique valid chunk record.
    [[nodiscard]] bool addChunk(NavigationWorldChunkRecord chunk);
    /// Initializes an empty archive from one complete generated-world batch.
    [[nodiscard]] std::optional<NavigationChunkBuildStats>
    addGeneratedChunks(std::vector<NavigationWorldChunkRecord> chunks,
                       const NavigationChunkBuildSettings& settings = {});
    /// Replaces existing generated chunks and rebakes only their local topology.
    [[nodiscard]] std::optional<NavigationChunkBuildStats>
    rebuildGeneratedChunks(const std::vector<NavigationWorldChunkRecord>& replacements,
                           const NavigationChunkBuildSettings& settings = {});
    [[nodiscard]] bool addDelta(NavigationWorldDelta delta);
    void clear();

    [[nodiscard]] const std::vector<NavigationWorldChunkRecord>& chunks() const noexcept {
        return chunks_;
    }
    [[nodiscard]] const std::vector<NavigationWorldDelta>& deltas() const noexcept {
        return deltas_;
    }
    [[nodiscard]] NavigationWorldDeltaResult applyDeltas();
    [[nodiscard]] bool install(NavigationStreamingSystem& streaming) const;

    [[nodiscard]] bool serialize(std::ostream& output) const;
    [[nodiscard]] static std::optional<NavigationWorldArchive>
    deserialize(std::istream& input, const NavigationWorldArchiveLimits& limits = {});

private:
    std::vector<NavigationWorldChunkRecord> chunks_;
    std::vector<NavigationWorldDelta> deltas_;
};

} // namespace beyond_the_stars
