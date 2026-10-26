#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/world/geometry/geometry_provider.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

namespace rgn::engine::ground_streaming_detail {
namespace {

constexpr std::uint64_t hashOffset = UINT64_C(14695981039346656037);
constexpr std::uint64_t hashPrime = UINT64_C(1099511628211);

void mix(std::uint64_t& hash, std::uint64_t value) noexcept {
    hash ^= static_cast<std::uint32_t>(value);
    hash *= hashPrime;
    hash ^= static_cast<std::uint32_t>(value >> 32U);
    hash *= hashPrime;
}

void mix(std::uint64_t& hash, float value) noexcept {
    hash ^= std::bit_cast<std::uint32_t>(value);
    hash *= hashPrime;
}

std::uint64_t triangleFingerprint(const Triangle& triangle) noexcept {
    std::uint64_t hash = hashOffset;
    for (const Vec3 point : {triangle.a, triangle.b, triangle.c}) {
        mix(hash, point.x);
        mix(hash, point.y);
        mix(hash, point.z);
    }
    return hash;
}

struct TriangleBounds {
    Vec3 minimum;
    Vec3 maximum;
};

TriangleBounds triangleBounds(const Triangle& triangle) noexcept {
    return {{std::min({triangle.a.x, triangle.b.x, triangle.c.x}),
             std::min({triangle.a.y, triangle.b.y, triangle.c.y}),
             std::min({triangle.a.z, triangle.b.z, triangle.c.z})},
            {std::max({triangle.a.x, triangle.b.x, triangle.c.x}),
             std::max({triangle.a.y, triangle.b.y, triangle.c.y}),
             std::max({triangle.a.z, triangle.b.z, triangle.c.z})}};
}

bool intersects(TriangleBounds triangle, Aabb bounds) noexcept {
    return triangle.minimum.x <= bounds.max.x && triangle.maximum.x >= bounds.min.x
           && triangle.minimum.y <= bounds.max.y && triangle.maximum.y >= bounds.min.y
           && triangle.minimum.z <= bounds.max.z && triangle.maximum.z >= bounds.min.z;
}

bool coordinate(float value, double inverseTileSize, std::int32_t& output) noexcept {
    const double result = std::floor(static_cast<double>(value) * inverseTileSize);
    if (!std::isfinite(result)
        || result < static_cast<double>(std::numeric_limits<std::int32_t>::min())
        || result > static_cast<double>(std::numeric_limits<std::int32_t>::max()))
        return false;
    output = static_cast<std::int32_t>(result);
    return true;
}

Aabb coreBounds(TileCoordinate coordinateValue, Aabb verticalBounds, float tileSize) noexcept {
    const float minimumX = static_cast<float>(coordinateValue.x) * tileSize;
    const float minimumY = static_cast<float>(coordinateValue.y) * tileSize;
    return {{minimumX, minimumY, verticalBounds.min.z},
            {minimumX + tileSize, minimumY + tileSize, verticalBounds.max.z}};
}

Aabb expanded(Aabb bounds, float border) noexcept {
    bounds.min.x -= border;
    bounds.min.y -= border;
    bounds.max.x += border;
    bounds.max.y += border;
    return bounds;
}

} // namespace

PartitionResult partition(const GeometryProvider& geometry,
                          Aabb authoritativeBounds,
                          const GroundStreamingSettings& settings) {
    PartitionResult result;
    if (!authoritativeBounds.valid() || !settings.valid()) {
        result.message = "invalid Ground streaming partition input";
        return result;
    }

    const double inverseTileSize = 1.0 / static_cast<double>(settings.tileSize);
    std::int32_t authoritativeFirstX{};
    std::int32_t authoritativeLastX{};
    std::int32_t authoritativeFirstY{};
    std::int32_t authoritativeLastY{};
    if (!coordinate(authoritativeBounds.min.x, inverseTileSize, authoritativeFirstX)
        || !coordinate(std::nextafter(authoritativeBounds.max.x, authoritativeBounds.min.x),
                       inverseTileSize,
                       authoritativeLastX)
        || !coordinate(authoritativeBounds.min.y, inverseTileSize, authoritativeFirstY)
        || !coordinate(std::nextafter(authoritativeBounds.max.y, authoritativeBounds.min.y),
                       inverseTileSize,
                       authoritativeLastY)) {
        result.message = "Ground streaming bounds exceed the supported tile range";
        return result;
    }

    const auto authoritativeWidth = static_cast<std::uint64_t>(
        static_cast<std::int64_t>(authoritativeLastX) - authoritativeFirstX + 1);
    const auto authoritativeHeight = static_cast<std::uint64_t>(
        static_cast<std::int64_t>(authoritativeLastY) - authoritativeFirstY + 1);
    const bool denseIndexAvailable =
        authoritativeHeight != 0 && authoritativeWidth <= settings.maximumTiles
        && authoritativeHeight <= settings.maximumTiles
        && authoritativeWidth <= settings.maximumTiles / authoritativeHeight;
    std::vector<TileInput> denseTiles;
    if (denseIndexAvailable)
        denseTiles.resize(static_cast<std::size_t>(authoritativeWidth * authoritativeHeight));
    else
        result.tiles.reserve(settings.maximumTiles);

    std::size_t activeTileCount{};
    bool invalidCoordinate{};
    bool triangleBudgetExceeded{};
    bool referenceBudgetExceeded{};
    bool tileBudgetExceeded{};
    visitGeometryTriangles(geometry, [&](const Triangle& triangle) {
        if (invalidCoordinate || triangleBudgetExceeded || referenceBudgetExceeded
            || tileBudgetExceeded)
            return;
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            return;
        if (++result.inputTriangleCount > settings.maximumInputTriangles) {
            triangleBudgetExceeded = true;
            return;
        }
        const TriangleBounds bounds = triangleBounds(triangle);
        if (!intersects(bounds, authoritativeBounds))
            return;

        const float minimumX = bounds.minimum.x - settings.tileBorder;
        const float maximumX = bounds.maximum.x + settings.tileBorder;
        const float minimumY = bounds.minimum.y - settings.tileBorder;
        const float maximumY = bounds.maximum.y + settings.tileBorder;
        std::int32_t firstX{};
        std::int32_t lastX{};
        std::int32_t firstY{};
        std::int32_t lastY{};
        if (!coordinate(minimumX, inverseTileSize, firstX)
            || !coordinate(maximumX, inverseTileSize, lastX)
            || !coordinate(minimumY, inverseTileSize, firstY)
            || !coordinate(maximumY, inverseTileSize, lastY)) {
            invalidCoordinate = true;
            return;
        }
        firstX = std::max(firstX, authoritativeFirstX);
        lastX = std::min(lastX, authoritativeLastX);
        firstY = std::max(firstY, authoritativeFirstY);
        lastY = std::min(lastY, authoritativeLastY);
        if (firstX > lastX || firstY > lastY)
            return;
        const auto xCount = static_cast<std::uint64_t>(static_cast<std::int64_t>(lastX)
                                                       - static_cast<std::int64_t>(firstX))
                            + 1U;
        const auto yCount = static_cast<std::uint64_t>(static_cast<std::int64_t>(lastY)
                                                       - static_cast<std::int64_t>(firstY))
                            + 1U;
        if (xCount > settings.maximumTriangleReferences
            || yCount > settings.maximumTriangleReferences
            || xCount > settings.maximumTriangleReferences / yCount) {
            referenceBudgetExceeded = true;
            return;
        }
        const std::uint64_t triangleHash = triangleFingerprint(triangle);
        for (std::uint64_t xOffset = 0; xOffset < xCount; ++xOffset) {
            for (std::uint64_t yOffset = 0; yOffset < yCount; ++yOffset) {
                if (++result.triangleReferenceCount > settings.maximumTriangleReferences) {
                    referenceBudgetExceeded = true;
                    return;
                }
                const TileCoordinate tileCoordinate{
                    static_cast<std::int32_t>(static_cast<std::int64_t>(firstX)
                                              + static_cast<std::int64_t>(xOffset)),
                    static_cast<std::int32_t>(static_cast<std::int64_t>(firstY)
                                              + static_cast<std::int64_t>(yOffset))};
                TileInput* tilePointer{};
                bool inserted{};
                if (denseIndexAvailable) {
                    const auto denseX = static_cast<std::uint64_t>(
                        static_cast<std::int64_t>(tileCoordinate.x) - authoritativeFirstX);
                    const auto denseY = static_cast<std::uint64_t>(
                        static_cast<std::int64_t>(tileCoordinate.y) - authoritativeFirstY);
                    TileInput& tile =
                        denseTiles[static_cast<std::size_t>(denseX * authoritativeHeight + denseY)];
                    inserted = tile.triangles.empty();
                    tilePointer = &tile;
                } else {
                    auto [iterator, wasInserted] = result.tiles.try_emplace(tileCoordinate);
                    inserted = wasInserted;
                    tilePointer = &iterator->second;
                }
                TileInput& tile = *tilePointer;
                if (inserted) {
                    if (++activeTileCount > settings.maximumTiles) {
                        tileBudgetExceeded = true;
                        return;
                    }
                    tile.coordinate = tileCoordinate;
                    tile.coreBounds =
                        coreBounds(tileCoordinate, authoritativeBounds, settings.tileSize);
                    tile.buildBounds = expanded(tile.coreBounds, settings.tileBorder);
                }
                tile.triangles.push_back(triangle);
                tile.fingerprintExclusive ^= triangleHash;
                tile.fingerprintAdditive += triangleHash;
            }
        }
    });

    if (invalidCoordinate) {
        result.message = "Ground streaming coordinates exceed the supported tile range";
        return result;
    }
    if (triangleBudgetExceeded || referenceBudgetExceeded || tileBudgetExceeded) {
        result.status = GroundStreamingStatus::budgetExceeded;
        result.message = triangleBudgetExceeded ? "Ground streaming input triangle budget exceeded"
                         : referenceBudgetExceeded
                             ? "Ground streaming triangle-reference budget exceeded"
                             : "Ground streaming tile budget exceeded";
        return result;
    }

    if (denseIndexAvailable) {
        result.tiles.reserve(activeTileCount);
        for (TileInput& tile : denseTiles) {
            if (!tile.triangles.empty())
                result.tiles.emplace(tile.coordinate, std::move(tile));
        }
    }

    for (auto& [coordinateValue, tile] : result.tiles) {
        std::uint64_t hash = hashOffset;
        mix(hash, static_cast<std::uint64_t>(static_cast<std::uint32_t>(coordinateValue.x)));
        mix(hash, static_cast<std::uint64_t>(static_cast<std::uint32_t>(coordinateValue.y)));
        mix(hash, tile.fingerprintExclusive);
        mix(hash, tile.fingerprintAdditive);
        mix(hash, static_cast<std::uint64_t>(tile.triangles.size()));
        // Build bounds are raster input too: equal triangles/policy with another vertical
        // origin can produce different quantized surfaces, and the upper bound changes the
        // published field. Include all six coordinates before the owner compares identities.
        // This adds O(1) time per captured tile, O(1) auxiliary space and no retained storage
        // or callbacks; triangle capture/build/publication and hash-collision handling remain
        // unchanged. Identical bounds still reuse the existing graph without publication.
        for (const Vec3 point : {tile.buildBounds.min, tile.buildBounds.max}) {
            mix(hash, point.x);
            mix(hash, point.y);
            mix(hash, point.z);
        }
        tile.fingerprint = hash;
    }
    result.status = GroundStreamingStatus::success;
    return result;
}

std::uint64_t fingerprint(const GroundBuildSettings& settings) noexcept {
    std::uint64_t hash = hashOffset;
    mix(hash, settings.cellSize);
    mix(hash, settings.cellHeight);
    mix(hash, settings.maximumWalkableSlopeDegrees);
    mix(hash, settings.agentHeight);
    mix(hash, settings.agentRadius);
    mix(hash, settings.maximumClimb);
    mix(hash, settings.maximumJumpRise);
    mix(hash, settings.maximumJumpDistance);
    mix(hash, settings.maximumFallDistance);
    mix(hash, settings.maximumEdgeLength);
    mix(hash, settings.maximumEdgeError);
    mix(hash, static_cast<std::uint64_t>(settings.minimumRegionSize));
    mix(hash, static_cast<std::uint64_t>(settings.mergedRegionSize));
    mix(hash,
        static_cast<std::uint64_t>(static_cast<std::underlying_type_t<GroundRegionPartitioning>>(
            settings.regionPartitioning)));
    mix(hash, static_cast<std::uint64_t>(settings.maximumVerticesPerPolygon));
    mix(hash, settings.detailSampleDistance);
    mix(hash, settings.detailSampleMaximumError);
    mix(hash, static_cast<std::uint64_t>(settings.spanMergeThreshold));
    mix(hash, settings.maximumTriangles);
    mix(hash, settings.maximumCellCount);
    mix(hash, settings.maximumPathPolygons);
    mix(hash, settings.maximumStraightPathPoints);
    mix(hash, settings.maximumGeneratedLinks);
    mix(hash, settings.candidateLinkOversampling);
    mix(hash, settings.maximumCandidateLinks);
    mix(hash, settings.maximumRejectedLinkDiagnostics);
    mix(hash, settings.maximumInspectionCells);
    return hash;
}

bool insideAuthoritativeRange(TileCoordinate coordinateValue,
                              Aabb authoritativeBounds,
                              float tileSize) noexcept {
    const Aabb bounds = coreBounds(coordinateValue, authoritativeBounds, tileSize);
    return bounds.min.x >= authoritativeBounds.min.x && bounds.max.x <= authoritativeBounds.max.x
           && bounds.min.y >= authoritativeBounds.min.y
           && bounds.max.y <= authoritativeBounds.max.y;
}

} // namespace rgn::engine::ground_streaming_detail
