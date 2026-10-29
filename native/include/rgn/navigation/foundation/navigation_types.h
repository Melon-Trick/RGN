#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace rgn {

/// Hierarchical spatial key used for deterministic voxel ordering.
using SpatialCode = std::uint64_t;
/// Stable identity of one independently built navigation volume.
using VolumeId = std::uint64_t;
/// Stable identity of one streamable navigation chunk.
using NavigationChunkId = std::uint64_t;
/// Stable identity of a moving navigation reference frame.
using NavigationReferenceFrameId = std::uint64_t;
/// Hierarchy layer index, where zero is the finest stored layer.
using LayerIndex = std::uint8_t;
/// Index of a node inside one hierarchy layer.
using NodeIndex = std::uint32_t;
/// Signed leaf-node index; negative values represent absence.
using LeafIndex = std::int32_t;
/// Index of one sub-cell within a compact hierarchy node.
using SubNodeIndex = std::uint8_t;
/// Encoded cardinal neighbour direction.
using NeighbourDirection = std::uint8_t;

/// On-disk navigation-volume format version.
enum class NavigationVersion : std::uint8_t {
    initial = 1,
    stableVolumeIdentity = 2,
    latest = stableVolumeIdentity,
};

/// Compact, validated address of a node/sub-node in a volume hierarchy.
struct NodeAddress {
    static constexpr LayerIndex invalidLayer = 15;
    static constexpr NodeIndex maximumNodeIndex = (1U << 22U) - 1U;
    static constexpr SubNodeIndex maximumSubNodeIndex = 63;

    LayerIndex layer{invalidLayer};
    NodeIndex node{};
    SubNodeIndex subNode{};

    constexpr NodeAddress() noexcept = default;
    constexpr NodeAddress(LayerIndex layerValue,
                          NodeIndex nodeValue,
                          SubNodeIndex subNodeValue = 0) noexcept
        : layer(layerValue), node(nodeValue), subNode(subNodeValue) {}
    explicit constexpr NodeAddress(std::uint32_t packed) noexcept
        : layer(static_cast<LayerIndex>((packed >> 28U) & 0x0FU)),
          node((packed >> 6U) & maximumNodeIndex),
          subNode(static_cast<SubNodeIndex>(packed & maximumSubNodeIndex)) {}

    [[nodiscard]] constexpr bool valid() const noexcept {
        return layer < invalidLayer && node <= maximumNodeIndex && subNode <= maximumSubNodeIndex;
    }
    [[nodiscard]] constexpr std::uint32_t packed() const noexcept {
        return valid() ? (static_cast<std::uint32_t>(layer) << 28U) | (node << 6U) | subNode
                       : std::numeric_limits<std::uint32_t>::max();
    }
    constexpr bool operator==(const NodeAddress&) const noexcept = default;
};

/// Compact occupancy of the 64 sub-cells represented by one leaf.
struct NavigationLeafNode {
    std::uint64_t occlusionMask{};

    [[nodiscard]] constexpr bool subNodeOccluded(SubNodeIndex index) const noexcept {
        return index <= NodeAddress::maximumSubNodeIndex
               && (occlusionMask & (std::uint64_t{1} << index)) != 0;
    }
    [[nodiscard]] constexpr bool completelyOccluded() const noexcept {
        return occlusionMask == std::numeric_limits<std::uint64_t>::max();
    }
    [[nodiscard]] constexpr bool empty() const noexcept {
        return occlusionMask == 0;
    }
};

/// Sparse hierarchy node with child and cardinal-neighbour links.
struct NavigationNode {
    SpatialCode spatialCode{};
    NodeAddress firstChild;
    std::array<NodeAddress, 6> neighbours{};
    std::uint8_t occupiedChildrenMask{};

    [[nodiscard]] constexpr bool hasChildren() const noexcept {
        return firstChild.valid();
    }
    [[nodiscard]] constexpr bool childOccupied(std::uint8_t child) const noexcept {
        return child < 8 && (occupiedChildrenMask & (std::uint32_t{1} << child)) != 0;
    }
};

/// Directed connection between voxels in the same or different volumes.
struct NavigationVoxelConnection {
    VolumeId localVolume{};
    SpatialCode local{};
    VolumeId remoteVolume{};
    SpatialCode remote{};
    LayerIndex localLayer{};
    LayerIndex remoteLayer{};
    constexpr bool operator==(const NavigationVoxelConnection&) const noexcept = default;
};

/// All cross-volume portal cells between a pair of volumes.
struct NavigationChunkAdjacency {
    VolumeId firstVolume{};
    VolumeId secondVolume{};
    std::vector<NavigationVoxelConnection> portals;
};

/// Lightweight engine-neutral three-dimensional float vector.
struct Vec3 {
    float x{};
    float y{};
    float z{};

    [[nodiscard]] bool finite() const noexcept;
    /// Raw binary32 dot product; squaring can underflow or overflow.
    [[nodiscard]] float lengthSquared() const noexcept;
    /// Range-stable norm of finite components; infinity if the norm exceeds float.
    [[nodiscard]] float length() const noexcept;
    /// Zero if length() <= epsilon; otherwise a normalized finite direction,
    /// including finite inputs whose squared magnitude is unrepresentable.
    [[nodiscard]] Vec3 normalized(float epsilon = 1.0e-6F) const noexcept;

    constexpr Vec3 operator+() const noexcept {
        return *this;
    }
    constexpr Vec3 operator-() const noexcept {
        return {-x, -y, -z};
    }
    constexpr Vec3& operator+=(const Vec3 rhs) noexcept {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        return *this;
    }
    constexpr Vec3& operator-=(const Vec3 rhs) noexcept {
        x -= rhs.x;
        y -= rhs.y;
        z -= rhs.z;
        return *this;
    }
    constexpr Vec3& operator*=(const float scalar) noexcept {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        return *this;
    }
    constexpr Vec3& operator/=(const float scalar) noexcept {
        x /= scalar;
        y /= scalar;
        z /= scalar;
        return *this;
    }
    constexpr bool operator==(const Vec3&) const noexcept = default;
};

constexpr Vec3 operator+(Vec3 lhs, const Vec3 rhs) noexcept {
    return lhs += rhs;
}
constexpr Vec3 operator-(Vec3 lhs, const Vec3 rhs) noexcept {
    return lhs -= rhs;
}
constexpr Vec3 operator*(Vec3 value, const float scalar) noexcept {
    return value *= scalar;
}
constexpr Vec3 operator*(const float scalar, Vec3 value) noexcept {
    return value *= scalar;
}
constexpr Vec3 operator/(Vec3 value, const float scalar) noexcept {
    return value /= scalar;
}
/// Returns the component-wise product of two vectors.
constexpr Vec3 multiply(const Vec3 lhs, const Vec3 rhs) noexcept {
    return {lhs.x * rhs.x, lhs.y * rhs.y, lhs.z * rhs.z};
}
/// Returns the scalar dot product.
constexpr float dot(const Vec3 lhs, const Vec3 rhs) noexcept {
    return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
}
/// Returns the right-handed cross product.
constexpr Vec3 cross(const Vec3 lhs, const Vec3 rhs) noexcept {
    return {lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x};
}
/// Returns Euclidean distance between two points.
[[nodiscard]] float distance(Vec3 lhs, Vec3 rhs) noexcept;
/// Returns squared Euclidean distance between two points.
[[nodiscard]] float distanceSquared(Vec3 lhs, Vec3 rhs) noexcept;
/// Linearly interpolates without clamping @p t.
[[nodiscard]] Vec3 lerp(Vec3 lhs, Vec3 rhs, float t) noexcept;

/// Integer voxel coordinate.
struct Int3 {
    std::int32_t x{};
    std::int32_t y{};
    std::int32_t z{};
    constexpr bool operator==(const Int3&) const noexcept = default;
    constexpr Int3 operator+(const Int3 rhs) const noexcept {
        return {x + rhs.x, y + rhs.y, z + rhs.z};
    }
    constexpr Int3 operator-(const Int3 rhs) const noexcept {
        return {x - rhs.x, y - rhs.y, z - rhs.z};
    }
};

/// Stable hash adapter for Int3 unordered containers.
struct Int3Hash {
    [[nodiscard]] std::size_t operator()(Int3 value) const noexcept;
};

/// Axis-aligned world-space bounding box.
struct Aabb {
    Vec3 min{};
    Vec3 max{};

    constexpr bool operator==(const Aabb&) const noexcept = default;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] Vec3 center() const noexcept {
        return (min + max) * 0.5F;
    }
    [[nodiscard]] Vec3 size() const noexcept {
        return max - min;
    }
    [[nodiscard]] Vec3 extent() const noexcept {
        return size() * 0.5F;
    }
    [[nodiscard]] bool contains(Vec3 point, float epsilon = 0.0F) const noexcept;
    [[nodiscard]] bool intersects(const Aabb& other, float epsilon = 0.0F) const noexcept;
    [[nodiscard]] Aabb expanded(float amount) const noexcept;
    /// Smallest enclosing box of two valid boxes; preserves operand order for ties.
    [[nodiscard]] Aabb merged(const Aabb& other) const noexcept;
    [[nodiscard]] Vec3 closestPoint(Vec3 point) const noexcept;
};

/// Engine-neutral three-dimensional triangle.
struct Triangle {
    Vec3 a{};
    Vec3 b{};
    Vec3 c{};
    [[nodiscard]] Aabb bounds() const noexcept;
    [[nodiscard]] Vec3 normal() const noexcept;
};

/// Parametric [0,1] interval where a finite segment intersects a box.
struct SegmentAabbIntersection {
    bool hit{};
    float entry{};
    float exit{};
};

/// Intersects the segment from @p start to @p end with @p box.
[[nodiscard]] SegmentAabbIntersection
intersectSegmentAabb(Vec3 start, Vec3 end, const Aabb& box) noexcept;
} // namespace rgn
