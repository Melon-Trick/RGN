#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/geometry_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace beyond_the_stars::ground::streaming_detail {
namespace {

constexpr std::uint64_t hashOffset = UINT64_C(14695981039346656037);
constexpr std::uint64_t hashPrime = UINT64_C(1099511628211);

void mix(std::uint64_t& hash, std::uint64_t value) noexcept {
    for (unsigned int shift = 0; shift < 64U; shift += 8U) {
        hash ^= (value >> shift) & UINT64_C(0xff);
        hash *= hashPrime;
    }
}

void mix(std::uint64_t& hash, float value) noexcept {
    mix(hash, static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(value)));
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

bool intersects(const Triangle& triangle, Aabb bounds) noexcept {
    const Vec3 minimum{std::min({triangle.a.x, triangle.b.x, triangle.c.x}),
                       std::min({triangle.a.y, triangle.b.y, triangle.c.y}),
                       std::min({triangle.a.z, triangle.b.z, triangle.c.z})};
    const Vec3 maximum{std::max({triangle.a.x, triangle.b.x, triangle.c.x}),
                       std::max({triangle.a.y, triangle.b.y, triangle.c.y}),
                       std::max({triangle.a.z, triangle.b.z, triangle.c.z})};
    return minimum.x <= bounds.max.x && maximum.x >= bounds.min.x && minimum.y <= bounds.max.y
           && maximum.y >= bounds.min.y && minimum.z <= bounds.max.z && maximum.z >= bounds.min.z;
}

bool coordinate(float value, float tileSize, std::int32_t& output) noexcept {
    const double result = std::floor(static_cast<double>(value) / static_cast<double>(tileSize));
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

std::size_t TileCoordinateHash::operator()(TileCoordinate coordinateValue) const noexcept {
    const auto x = static_cast<std::uint32_t>(coordinateValue.x);
    const auto y = static_cast<std::uint32_t>(coordinateValue.y);
    const std::uint64_t packed = (static_cast<std::uint64_t>(x) << 32U) | y;
    return static_cast<std::size_t>(packed ^ (packed >> 33U));
}

PartitionResult partition(const GeometryProvider& geometry,
                          Aabb authoritativeBounds,
                          const GroundStreamingSettings& settings) {
    PartitionResult result;
    if (!authoritativeBounds.valid() || !settings.valid()) {
        result.message = "invalid Ground streaming partition input";
        return result;
    }

    std::int32_t authoritativeFirstX{};
    std::int32_t authoritativeLastX{};
    std::int32_t authoritativeFirstY{};
    std::int32_t authoritativeLastY{};
    if (!coordinate(authoritativeBounds.min.x, settings.tileSize, authoritativeFirstX)
        || !coordinate(std::nextafter(authoritativeBounds.max.x, authoritativeBounds.min.x),
                       settings.tileSize,
                       authoritativeLastX)
        || !coordinate(authoritativeBounds.min.y, settings.tileSize, authoritativeFirstY)
        || !coordinate(std::nextafter(authoritativeBounds.max.y, authoritativeBounds.min.y),
                       settings.tileSize,
                       authoritativeLastY)) {
        result.message = "Ground streaming bounds exceed the supported tile range";
        return result;
    }

    bool invalidCoordinate{};
    bool triangleBudgetExceeded{};
    bool referenceBudgetExceeded{};
    visitGeometryTriangles(geometry, [&](const Triangle& triangle) {
        if (invalidCoordinate || triangleBudgetExceeded || referenceBudgetExceeded)
            return;
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            return;
        if (++result.inputTriangleCount > settings.maximumInputTriangles) {
            triangleBudgetExceeded = true;
            return;
        }
        if (!intersects(triangle, authoritativeBounds))
            return;

        const float minimumX =
            std::min({triangle.a.x, triangle.b.x, triangle.c.x}) - settings.tileBorder;
        const float maximumX =
            std::max({triangle.a.x, triangle.b.x, triangle.c.x}) + settings.tileBorder;
        const float minimumY =
            std::min({triangle.a.y, triangle.b.y, triangle.c.y}) - settings.tileBorder;
        const float maximumY =
            std::max({triangle.a.y, triangle.b.y, triangle.c.y}) + settings.tileBorder;
        std::int32_t firstX{};
        std::int32_t lastX{};
        std::int32_t firstY{};
        std::int32_t lastY{};
        if (!coordinate(minimumX, settings.tileSize, firstX)
            || !coordinate(maximumX, settings.tileSize, lastX)
            || !coordinate(minimumY, settings.tileSize, firstY)
            || !coordinate(maximumY, settings.tileSize, lastY)) {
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
                auto [iterator, inserted] = result.tiles.try_emplace(tileCoordinate);
                TileInput& tile = iterator->second;
                if (inserted) {
                    tile.coordinate = tileCoordinate;
                    tile.coreBounds =
                        coreBounds(tileCoordinate, authoritativeBounds, settings.tileSize);
                    tile.buildBounds = expanded(tile.coreBounds, settings.tileBorder);
                }
                tile.triangles.push_back(triangle);
            }
        }
    });

    if (invalidCoordinate) {
        result.message = "Ground streaming coordinates exceed the supported tile range";
        return result;
    }
    if (triangleBudgetExceeded || referenceBudgetExceeded
        || result.tiles.size() > settings.maximumTiles) {
        result.status = GroundStreamingStatus::budgetExceeded;
        result.message = triangleBudgetExceeded ? "Ground streaming input triangle budget exceeded"
                         : referenceBudgetExceeded
                             ? "Ground streaming triangle-reference budget exceeded"
                             : "Ground streaming tile budget exceeded";
        return result;
    }

    for (auto& [coordinateValue, tile] : result.tiles) {
        std::uint64_t exclusive{};
        std::uint64_t additive{};
        for (const Triangle& triangle : tile.triangles) {
            const std::uint64_t value = triangleFingerprint(triangle);
            exclusive ^= value;
            additive += value;
        }
        std::uint64_t hash = hashOffset;
        mix(hash, static_cast<std::uint64_t>(static_cast<std::uint32_t>(coordinateValue.x)));
        mix(hash, static_cast<std::uint64_t>(static_cast<std::uint32_t>(coordinateValue.y)));
        mix(hash, exclusive);
        mix(hash, additive);
        mix(hash, static_cast<std::uint64_t>(tile.triangles.size()));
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

} // namespace beyond_the_stars::ground::streaming_detail
