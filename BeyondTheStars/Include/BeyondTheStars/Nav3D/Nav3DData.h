#pragma once

#include <BeyondTheStars/Nav3D/Nav3DTypes.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace beyond_the_stars {

using MortonCode = std::uint64_t;
using VolumeId = std::uint64_t;

struct NodeAddress {
    static constexpr std::uint8_t invalidLayer = 15;
    static constexpr std::uint32_t maximumNodeIndex = (1U << 22U) - 1U;
    static constexpr std::uint8_t maximumSubNodeIndex = 63;

    std::uint8_t layer{invalidLayer};
    std::uint32_t node{};
    std::uint8_t subNode{};

    constexpr NodeAddress() noexcept = default;
    constexpr NodeAddress(std::uint8_t layerValue, std::uint32_t nodeValue,
                          std::uint8_t subNodeValue = 0) noexcept
        : layer(layerValue), node(nodeValue), subNode(subNodeValue) {}
    explicit constexpr NodeAddress(std::uint32_t packed) noexcept
        : layer(static_cast<std::uint8_t>((packed >> 28U) & 0x0FU)),
          node((packed >> 6U) & maximumNodeIndex),
          subNode(static_cast<std::uint8_t>(packed & maximumSubNodeIndex)) {}

    [[nodiscard]] constexpr bool valid() const noexcept {
        return layer < invalidLayer && node <= maximumNodeIndex && subNode <= maximumSubNodeIndex;
    }
    [[nodiscard]] constexpr std::uint32_t packed() const noexcept {
        return valid() ? (static_cast<std::uint32_t>(layer) << 28U) | (node << 6U) | subNode
                       : std::numeric_limits<std::uint32_t>::max();
    }
    constexpr bool operator==(const NodeAddress&) const noexcept = default;
};

class GeometryProvider {
public:
    virtual ~GeometryProvider() = default;
    virtual void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const = 0;
};

class TriangleSoup final : public GeometryProvider {
public:
    TriangleSoup() = default;
    explicit TriangleSoup(std::vector<Triangle> triangles) : triangles_(std::move(triangles)) {}
    void add(Triangle triangle) { triangles_.push_back(triangle); }
    [[nodiscard]] const std::vector<Triangle>& triangles() const noexcept { return triangles_; }
    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override;
private:
    std::vector<Triangle> triangles_;
};

enum class BuildError {
    none,
    invalidBounds,
    invalidVoxelSize,
    gridTooLarge,
    coordinateOverflow,
    invalidData,
    ioFailure,
};

struct BuildSettings {
    float voxelSize{1.0F};
    float obstaclePadding{};
    std::uint64_t maximumVoxelCount{16'777'216ULL};
};

struct SvoStats {
    Int3 dimensions{};
    std::uint64_t voxelCount{};
    std::size_t occupiedVoxelCount{};
    std::size_t leafCount{};
    std::vector<std::size_t> occupiedNodesPerLayer;
    std::uint64_t revision{};
};

struct SerializationLimits {
    std::uint64_t maximumVoxelCount{67'108'864ULL};
    std::uint64_t maximumOccupiedVoxelCount{16'777'216ULL};
};

class Volume;

struct BuildResult {
    std::shared_ptr<Volume> volume;
    BuildError error{BuildError::none};
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept { return volume != nullptr && error == BuildError::none; }
};

class Volume final {
public:
    static BuildResult build(Aabb volumeBounds, const GeometryProvider& geometry,
                             BuildSettings settings = {});
    static BuildResult empty(Aabb volumeBounds, BuildSettings settings = {});

    Volume(const Volume&) = delete;
    Volume& operator=(const Volume&) = delete;

    [[nodiscard]] VolumeId id() const noexcept { return id_; }
    [[nodiscard]] const Aabb& volumeBounds() const noexcept { return volumeBounds_; }
    [[nodiscard]] const Aabb& navigationBounds() const noexcept { return navigationBounds_; }
    [[nodiscard]] float voxelSize() const noexcept { return voxelSize_; }
    [[nodiscard]] Int3 dimensions() const noexcept { return dimensions_; }
    [[nodiscard]] std::uint64_t revision() const noexcept { return revision_.load(); }
    [[nodiscard]] SvoStats stats() const;
    [[nodiscard]] bool serialize(std::ostream& output) const;
    static BuildResult deserialize(std::istream& input, const SerializationLimits& limits = {});

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept;
    [[nodiscard]] bool contains(Vec3 point) const noexcept { return volumeBounds_.contains(point); }
    [[nodiscard]] std::optional<Int3> worldToVoxel(Vec3 point) const noexcept;
    [[nodiscard]] Vec3 voxelCenter(Int3 coordinate) const noexcept;
    [[nodiscard]] Aabb voxelBounds(Int3 coordinate) const noexcept;
    [[nodiscard]] bool occupied(Int3 coordinate) const;
    [[nodiscard]] bool traversable(Int3 coordinate, float radius = 0.0F) const;
    [[nodiscard]] std::vector<Int3> freeNeighbours(Int3 coordinate, int connectivity = 26,
                                                   float radius = 0.0F) const;
    [[nodiscard]] std::optional<Int3> closestFree(Vec3 point, float radius = 0.0F,
                                                  std::size_t maximumVisited = 100'000) const;
    [[nodiscard]] std::vector<Int3> occupiedVoxels() const;
    [[nodiscard]] std::uint64_t leafMask(Int3 leafCoordinate) const;

    bool setOccupied(Int3 coordinate, bool value);
    std::size_t setOccupied(const Aabb& area, bool value);

private:
    Volume(Aabb volumeBounds, Aabb navigationBounds, float voxelSize, Int3 dimensions);
    static BuildResult create(Aabb volumeBounds, BuildSettings settings);
    void rebuildHierarchyLocked();
    [[nodiscard]] bool traversableLocked(Int3 coordinate, float radius) const;

    VolumeId id_{};
    Aabb volumeBounds_{};
    Aabb navigationBounds_{};
    float voxelSize_{};
    Int3 dimensions_{};
    mutable std::shared_mutex mutex_;
    std::unordered_set<Int3, Int3Hash> occupied_;
    std::unordered_map<MortonCode, std::uint64_t> leafMasks_;
    std::vector<std::size_t> occupiedNodesPerLayer_;
    std::atomic<std::uint64_t> revision_{1};
};

[[nodiscard]] MortonCode mortonEncode(Int3 coordinate) noexcept;
[[nodiscard]] Int3 mortonDecode(MortonCode code) noexcept;

} // namespace beyond_the_stars
