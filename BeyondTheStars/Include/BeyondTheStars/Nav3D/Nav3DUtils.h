#pragma once

#include <BeyondTheStars/Nav3D/Nav3DTypes.h>

#include <cstddef>
#include <optional>

namespace beyond_the_stars {

class Nav3DDataChunk;

struct RayBoxIntersection {
    float entryDistance{};
    float exitDistance{};
};

[[nodiscard]] MortonCode mortonEncode(Int3 coordinate) noexcept;
[[nodiscard]] Int3 mortonDecode(MortonCode code) noexcept;
[[nodiscard]] constexpr MortonCode parentMortonCode(MortonCode child) noexcept {
    return child >> 3U;
}
[[nodiscard]] constexpr MortonCode firstChildMortonCode(MortonCode parent) noexcept {
    return parent << 3U;
}
[[nodiscard]] Vec3 subNodeOffset(std::uint8_t subNodeIndex, float nodeExtent) noexcept;
[[nodiscard]] std::optional<RayBoxIntersection> rayBoxIntersection(
    const Aabb& box, Vec3 rayOrigin, Vec3 rayDirection, float rayLength) noexcept;
[[nodiscard]] float boxDistance(const Aabb& first, const Aabb& second) noexcept;

[[nodiscard]] bool identifyBoundaryVoxels(
    Nav3DDataChunk& chunk, std::size_t maximumBoundaryVoxels = 1'000'000);
[[nodiscard]] bool areChunksAdjacent(
    const Nav3DDataChunk& first, const Nav3DDataChunk& second, float threshold) noexcept;
[[nodiscard]] bool buildAdjacencyBetweenChunks(
    Nav3DDataChunk& first, Nav3DDataChunk& second, float maximumGap,
    std::size_t maximumNeighboursPerVoxel = 3);

} // namespace beyond_the_stars
