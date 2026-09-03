#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {

struct TileCoordinate {
    std::int32_t x{};
    std::int32_t y{};

    constexpr bool operator==(const TileCoordinate&) const noexcept = default;
};

struct TileCoordinateHash {
    [[nodiscard]] std::size_t operator()(TileCoordinate coordinate) const noexcept;
};

struct TileInput {
    TileCoordinate coordinate;
    Aabb coreBounds{};
    Aabb buildBounds{};
    std::vector<Triangle> triangles;
    std::uint64_t fingerprint{};
    std::uint64_t fingerprintExclusive{};
    std::uint64_t fingerprintAdditive{};
};

struct PartitionResult {
    GroundStreamingStatus status{GroundStreamingStatus::invalidInput};
    std::size_t inputTriangleCount{};
    std::size_t triangleReferenceCount{};
    std::unordered_map<TileCoordinate, TileInput, TileCoordinateHash> tiles;
    std::string message;

    [[nodiscard]] explicit operator bool() const noexcept {
        return status == GroundStreamingStatus::success;
    }
};

[[nodiscard]] PartitionResult partition(const GeometryProvider& geometry,
                                        Aabb authoritativeBounds,
                                        const GroundStreamingSettings& settings);
[[nodiscard]] std::uint64_t fingerprint(const GroundBuildSettings& settings) noexcept;
[[nodiscard]] bool insideAuthoritativeRange(TileCoordinate coordinate,
                                            Aabb authoritativeBounds,
                                            float tileSize) noexcept;

} // namespace beyond_the_stars::ground::streaming_detail
