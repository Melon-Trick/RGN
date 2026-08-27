#pragma once

#include <BeyondTheStars/Nav3D/Nav3DData.h>

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include <optional>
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

struct Nav3DEdgeVoxel {
    struct AdjacentVoxel {
        VolumeId volume{};
        MortonCode morton{};
        constexpr bool operator==(const AdjacentVoxel&) const noexcept = default;
    };

    MortonCode morton{};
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

class Nav3DDataChunk final {
public:
    [[nodiscard]] bool addNavigationData(std::shared_ptr<Volume> volume);
    void releaseNavigationData() noexcept;
    [[nodiscard]] const std::vector<std::shared_ptr<Volume>>& navigationData() const noexcept {
        return navigationData_;
    }
    [[nodiscard]] std::shared_ptr<const Volume> primaryNavigationData() const noexcept;
    [[nodiscard]] std::optional<Aabb> bounds() const noexcept;

    [[nodiscard]] bool setBoundaryVoxels(std::vector<Nav3DEdgeVoxel> voxels);
    [[nodiscard]] const std::vector<Nav3DEdgeVoxel>& boundaryVoxels() const noexcept {
        return boundaryVoxels_;
    }
    [[nodiscard]] const Nav3DEdgeVoxel* boundaryVoxel(
        std::size_t volumeIndex, MortonCode morton) const noexcept;
    [[nodiscard]] const Nav3DEdgeVoxel* boundaryVoxel(MortonCode morton) const noexcept {
        return boundaryVoxel(0, morton);
    }

    [[nodiscard]] bool serialize(std::ostream& output) const;
    [[nodiscard]] static std::optional<Nav3DDataChunk> deserialize(
        std::istream& input, const DataChunkLimits& limits = {});

private:
    struct BoundaryKey {
        std::size_t volumeIndex{};
        MortonCode morton{};
        constexpr bool operator==(const BoundaryKey&) const noexcept = default;
    };
    struct BoundaryKeyHash {
        [[nodiscard]] std::size_t operator()(const BoundaryKey& key) const noexcept;
    };

    [[nodiscard]] bool rebuildBoundaryLookup();

    std::vector<std::shared_ptr<Volume>> navigationData_;
    std::vector<Nav3DEdgeVoxel> boundaryVoxels_;
    std::unordered_map<BoundaryKey, std::size_t, BoundaryKeyHash> boundaryLookup_;
};

} // namespace beyond_the_stars
