#pragma once

#include <BeyondTheStars/Navigation/NavigationTypes.h>

#include <cstddef>
#include <optional>

namespace beyond_the_stars {

class NavigationDataChunk;

struct RayBoxIntersection {
    float entryDistance{};
    float exitDistance{};
};

[[nodiscard]] SpatialCode spatialEncode(Int3 coordinate) noexcept;
[[nodiscard]] Int3 spatialDecode(SpatialCode code) noexcept;
[[nodiscard]] constexpr SpatialCode parentSpatialCode(SpatialCode child) noexcept {
    return child >> 3U;
}
[[nodiscard]] constexpr SpatialCode firstChildSpatialCode(SpatialCode parent) noexcept {
    return parent << 3U;
}
[[nodiscard]] Vec3 subNodeOffset(std::uint8_t subNodeIndex, float nodeExtent) noexcept;
[[nodiscard]] std::optional<RayBoxIntersection> rayBoxIntersection(
    const Aabb& box, Vec3 rayOrigin, Vec3 rayDirection, float rayLength) noexcept;
[[nodiscard]] float boxDistance(const Aabb& first, const Aabb& second) noexcept;

[[nodiscard]] bool identifyBoundaryVoxels(
    NavigationDataChunk& chunk, std::size_t maximumBoundaryVoxels = 1'000'000);
[[nodiscard]] bool areChunksAdjacent(
    const NavigationDataChunk& first, const NavigationDataChunk& second, float threshold) noexcept;
[[nodiscard]] bool buildAdjacencyBetweenChunks(
    NavigationDataChunk& first, NavigationDataChunk& second, float maximumGap,
    std::size_t maximumNeighboursPerVoxel = 3);

} // namespace beyond_the_stars
