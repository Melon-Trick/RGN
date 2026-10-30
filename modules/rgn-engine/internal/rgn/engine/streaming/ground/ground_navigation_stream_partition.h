#pragma once

#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/build/ground_raster_frame.h>
#include <rgn/navigation/ground/topology/ground_tile_coordinate.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace rgn::engine::ground_streaming_detail {

using ground::TileCoordinate;
using ground::TileCoordinateHash;

using ground::build_detail::RasterFrame;
using TileRaster = ground::build_detail::RasterBuildBounds;

struct TileInput {
    TileCoordinate coordinate;
    Aabb coreBounds{};
    TileRaster detailed;
    TileRaster initial;
    bool layoutPrepared{};
    bool detailedCoversInitial{};
    std::vector<Triangle> triangles;
    std::uint64_t fingerprint{};
    std::uint64_t fingerprintExclusive{};
    std::uint64_t fingerprintAdditive{};
    std::size_t detailedTriangleCount{};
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
                                        const GroundStreamingSettings& settings,
                                        const GroundBuildSettings& detailedSettings,
                                        const GroundBuildSettings& initialSettings,
                                        RasterFrame frame);
[[nodiscard]] std::uint64_t fingerprint(const GroundBuildSettings& settings) noexcept;
[[nodiscard]] bool insideAuthoritativeRange(TileCoordinate coordinate,
                                            Aabb authoritativeBounds,
                                            float tileSize) noexcept;

} // namespace rgn::engine::ground_streaming_detail
