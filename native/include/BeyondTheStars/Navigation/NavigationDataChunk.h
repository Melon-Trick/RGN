#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {

enum class BoundaryFace : std::uint8_t {
    minimumX = 1U << 0U,
    maximumX = 1U << 1U,
    minimumY = 1U << 2U,
    maximumY = 1U << 3U,
    minimumZ = 1U << 4U,
    maximumZ = 1U << 5U,
};

[[nodiscard]] constexpr std::uint8_t boundaryFaceBit(BoundaryFace face) noexcept {
    return static_cast<std::uint8_t>(face);
}

struct NavigationEdgeVoxel {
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

struct DataChunkLimits {
    std::size_t maximumVolumes{1024};
    std::size_t maximumBoundaryVoxels{1'000'000};
    std::size_t maximumAdjacencyEntries{4'000'000};
    SerializationLimits volumeLimits{};
};

struct NavigationChunkUpdateResult {
    std::size_t volumesTouched{};
    std::size_t voxelsChanged{};
    std::size_t hierarchyNodesTouched{};
};

class NavigationDataChunk final {
public:
    [[nodiscard]] bool addNavigationData(std::shared_ptr<Volume> volume);
    void releaseNavigationData() noexcept;
    [[nodiscard]] const std::vector<std::shared_ptr<Volume>>& navigationData() const noexcept {
        return navigationData_;
    }
    [[nodiscard]] std::shared_ptr<const Volume> primaryNavigationData() const noexcept;
    [[nodiscard]] std::optional<Aabb> bounds() const noexcept;
    [[nodiscard]] NavigationChunkUpdateResult replaceOccupied(
        const Aabb& area, std::span<const Int3> occupiedCoordinates);

    [[nodiscard]] bool setBoundaryVoxels(std::vector<NavigationEdgeVoxel> voxels);
    [[nodiscard]] const std::vector<NavigationEdgeVoxel>& boundaryVoxels() const noexcept {
        return boundaryVoxels_;
    }
    [[nodiscard]] const NavigationEdgeVoxel* boundaryVoxel(
        std::size_t volumeIndex, SpatialCode spatialCode) const noexcept;
    [[nodiscard]] const NavigationEdgeVoxel* boundaryVoxel(SpatialCode spatialCode) const noexcept {
        return boundaryVoxel(0, spatialCode);
    }

    [[nodiscard]] bool serialize(std::ostream& output) const;
    [[nodiscard]] static std::optional<NavigationDataChunk> deserialize(
        std::istream& input, const DataChunkLimits& limits = {});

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

    std::vector<std::shared_ptr<Volume>> navigationData_;
    std::vector<NavigationEdgeVoxel> boundaryVoxels_;
    std::unordered_map<BoundaryKey, std::size_t, BoundaryKeyHash> boundaryLookup_;
};

} // namespace beyond_the_stars
