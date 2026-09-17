#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {

/// Face bit used to classify chunk-boundary voxels.
enum class BoundaryFace : std::uint8_t {
    minimumX = 1U << 0U,
    maximumX = 1U << 1U,
    minimumY = 1U << 2U,
    maximumY = 1U << 3U,
    minimumZ = 1U << 4U,
    maximumZ = 1U << 5U,
};

/// Converts a BoundaryFace enumerator to its storage bit.
[[nodiscard]] constexpr std::uint8_t boundaryFaceBit(BoundaryFace face) noexcept {
    return static_cast<std::uint8_t>(face);
}

/// Navigable boundary cell and its resolved cross-chunk adjacency.
struct ChunkBoundaryVoxel {
    /// Target cell in a neighbouring volume.
    struct AdjacentVoxel {
        VolumeId volume{};
        SpatialCode spatialCode{};
        constexpr bool operator==(const AdjacentVoxel&) const noexcept = default;
    };

    SpatialCode spatialCode{};
    std::size_t volumeIndex{};
    std::uint8_t layer{};
    std::vector<AdjacentVoxel> adjacentChunkVoxels;
    bool navigable{};
    std::uint8_t boundaryFaces{};

    [[nodiscard]] bool on(BoundaryFace face) const noexcept {
        return (boundaryFaces & boundaryFaceBit(face)) != 0;
    }
};

/// Defensive allocation limits for chunk deserialization.
struct NavigationChunkLimits {
    std::size_t maximumVolumes{configuration::defaults::volume::chunkArchive::maximumVolumes};
    std::size_t maximumBoundaryVoxels{
        configuration::defaults::volume::chunkArchive::maximumBoundaryVoxels};
    std::size_t maximumAdjacencyEntries{
        configuration::defaults::volume::chunkArchive::maximumAdjacencyEntries};
    VolumeArchiveLimits volumeLimits{};
};

/// Work counters from an incremental occupied-voxel replacement.
struct NavigationChunkUpdateResult {
    std::size_t volumesTouched{};
    std::size_t voxelsChanged{};
    std::size_t hierarchyNodesTouched{};
};

/// Streamable group of volumes and precomputed cross-chunk boundary data.
class NavigationChunk final {
public:
    /// Adds a unique valid volume owner.
    [[nodiscard]] bool addVolume(std::shared_ptr<Volume> volume);
    void clearVolumes() noexcept;
    [[nodiscard]] const std::vector<std::shared_ptr<Volume>>& volumes() const noexcept {
        return volumes_;
    }
    [[nodiscard]] std::shared_ptr<const Volume> primaryVolume() const noexcept;
    [[nodiscard]] std::optional<Aabb> bounds() const noexcept;
    [[nodiscard]] NavigationChunkUpdateResult
    replaceOccupied(const Aabb& area, std::span<const Int3> occupiedCoordinates);

    [[nodiscard]] bool setBoundaryVoxels(std::vector<ChunkBoundaryVoxel> voxels);
    [[nodiscard]] const std::vector<ChunkBoundaryVoxel>& boundaryVoxels() const noexcept {
        return boundaryVoxels_;
    }
    [[nodiscard]] const ChunkBoundaryVoxel* boundaryVoxel(std::size_t volumeIndex,
                                                          SpatialCode spatialCode) const noexcept;
    [[nodiscard]] const ChunkBoundaryVoxel* boundaryVoxel(SpatialCode spatialCode) const noexcept {
        return boundaryVoxel(0, spatialCode);
    }

    [[nodiscard]] bool serialize(std::ostream& output) const;
    [[nodiscard]] static std::optional<NavigationChunk>
    deserialize(std::istream& input, const NavigationChunkLimits& limits = {});

private:
    struct BoundaryKey {
        std::size_t volumeIndex{};
        SpatialCode spatialCode{};
        constexpr bool operator==(const BoundaryKey&) const noexcept = default;
    };
    struct BoundaryKeyHash {
        [[nodiscard]] std::size_t operator()(const BoundaryKey& key) const noexcept;
    };

    [[nodiscard]] bool rebuildBoundaryLookup();

    std::vector<std::shared_ptr<Volume>> volumes_;
    std::vector<ChunkBoundaryVoxel> boundaryVoxels_;
    std::unordered_map<BoundaryKey, std::size_t, BoundaryKeyHash> boundaryLookup_;
};

} // namespace beyond_the_stars
