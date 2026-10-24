#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/partition/strategy.h>
#include <rgn/navigation/ground/query/ground_query_mesh.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ground_builder.h>
#include <limits>
#include <optional>

namespace rgn::ground::build_detail {
// Private value contract for the existing adapted builder, not user defaults. Every
// member is assigned from one accepted policy before this value leaves preparation.
struct QuantizedBuildSettings {
    int walkableHeight{};
    int walkableClimb{};
    int walkableRadius{};
    int maximumEdgeLength{};
    std::int64_t minimumRegionArea{};
    std::int64_t mergedRegionArea{};
    float detailSampleDistance{};
    float detailSampleMaximumError{};
};

// Existing provider encoding: intervals below 0.9 disable sampling BEFORE the
// multiplication by cellSize. Preserve that interpretation and binary32 results;
// this sentinel is neither a new default nor a hidden user resolution override.
inline constexpr float minimumEnabledDetailSamplingDistance = 0.9F;

[[nodiscard]] inline bool scalarSettingsValid(const GroundBuildSettings& settings) noexcept {
    return std::isfinite(settings.cellSize) && settings.cellSize > 0.0F
           && std::isfinite(settings.cellHeight) && settings.cellHeight > 0.0F
           && std::isfinite(settings.maximumWalkableSlopeDegrees)
           && settings.maximumWalkableSlopeDegrees >= 0.0F
           && settings.maximumWalkableSlopeDegrees < 90.0F && std::isfinite(settings.agentHeight)
           && settings.agentHeight > 0.0F && std::isfinite(settings.agentRadius)
           && settings.agentRadius >= 0.0F && std::isfinite(settings.maximumClimb)
           && settings.maximumClimb >= 0.0F && std::isfinite(settings.maximumJumpRise)
           && settings.maximumJumpRise >= settings.maximumClimb
           && std::isfinite(settings.maximumJumpDistance) && settings.maximumJumpDistance >= 0.0F
           && std::isfinite(settings.maximumFallDistance) && settings.maximumFallDistance >= 0.0F
           && std::isfinite(settings.maximumEdgeLength) && settings.maximumEdgeLength >= 0.0F
           && std::isfinite(settings.maximumEdgeError) && settings.maximumEdgeError >= 0.0F
           && settings.minimumRegionSize >= 0 && settings.mergedRegionSize >= 0
           && (regionPartition(settings.regionPartitioning) != nullptr)
           && settings.maximumVerticesPerPolygon >= 3
           && settings.maximumVerticesPerPolygon <= RGN_GROUND_QUERY_VERTS_PER_POLYGON
           && std::isfinite(settings.detailSampleDistance) && settings.detailSampleDistance >= 0.0F
           && std::isfinite(settings.detailSampleMaximumError)
           && settings.detailSampleMaximumError >= 0.0F && settings.spanMergeThreshold >= 0
           && settings.maximumTriangles > 0 && settings.maximumCellCount > 0
           && settings.maximumPathPolygons > 0 && settings.maximumStraightPathPoints > 1
           && settings.maximumPathPolygons
                  <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && settings.maximumStraightPathPoints
                  <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && settings.maximumGeneratedLinks
                  <= static_cast<std::size_t>(std::numeric_limits<int>::max())
           && settings.candidateLinkOversampling > 0 && settings.maximumCandidateLinks > 0;
}

// Nonnegative binary32 value -> native index (truncate after caller rounding). Compare in binary64
// before casting: casting INT_MAX to float rounds upward on the supported 32-bit-int ABI.
// Consequently a float comparison against float(INT_MAX) would admit 2^31.
[[nodiscard]] inline bool nativeIndex(float rounded, int& result) noexcept {
    static_assert(std::numeric_limits<int>::digits <= std::numeric_limits<double>::digits);
    if (!std::isfinite(rounded) || rounded < 0
        || static_cast<double>(rounded) > static_cast<double>(std::numeric_limits<int>::max()))
        return false;
    result = static_cast<int>(rounded);
    return true;
}

// Public extents are nonnegative int32 values. Their exact squares fit int64:
// widen BEFORE multiplying, retaining the complete public domain (including the
// schema's billion-cell extent). Only these scalar thresholds grow, not per-region
// counts or any span/region allocation. O(1) time/space, no allocation or saturation.
[[nodiscard]] inline std::int64_t regionArea(int extent) noexcept {
    static_assert(std::numeric_limits<int>::digits <= 31);
    const auto wide = static_cast<std::int64_t>(extent);
    return wide * wide;
}

// Synchronous policy -> checked private value. No geometry, callback, allocation,
// clock, publication or retained state. Refusal is nullopt, with no partial output.
// Preserve the original binary32 division/product and ceil/floor/truncation order;
// no clamping or widening of those floating operations, and no radius fallback. Only derived
// values that cannot be represented by the existing builder are newly rejected.
// O(1) time/auxiliary space; floating status flags may be raised by the same arithmetic.
[[nodiscard]] inline std::optional<QuantizedBuildSettings>
prepareBuildSettings(const GroundBuildSettings& settings) noexcept {
    if (!scalarSettingsValid(settings))
        return std::nullopt;
    QuantizedBuildSettings result;
    if (!nativeIndex(std::ceil(settings.agentHeight / settings.cellHeight), result.walkableHeight)
        || !nativeIndex(std::floor(settings.maximumClimb / settings.cellHeight),
                        result.walkableClimb)
        || !nativeIndex(std::ceil(settings.agentRadius / settings.cellSize), result.walkableRadius)
        || !nativeIndex(settings.maximumEdgeLength / settings.cellSize, result.maximumEdgeLength))
        return std::nullopt;
    result.minimumRegionArea = regionArea(settings.minimumRegionSize);
    result.mergedRegionArea = regionArea(settings.mergedRegionSize);
    result.detailSampleDistance =
        settings.detailSampleDistance < minimumEnabledDetailSamplingDistance
            ? 0.0F
            : settings.cellSize * settings.detailSampleDistance;
    result.detailSampleMaximumError = settings.cellHeight * settings.detailSampleMaximumError;
    if (!std::isfinite(result.detailSampleDistance)
        || !std::isfinite(result.detailSampleMaximumError))
        return std::nullopt;
    return result;
}

struct RasterGridPreparation {
    GroundBuildStatus status{GroundBuildStatus::invalidInput};
    int width{};
    int depth{};
};

// Borrows scalar-valid policy and finite ordered bounds. The old ceil-based cell
// admission and lround grid primitive remain authoritative: this is no change of
// raster coverage. Budget refusal stays distinct from an unrepresentable native
// index/byte count. A ready result guarantees width*depth fits int throughout the
// adapted kernels, and the heightfield pointer-array byte count fits size_t.
// O(1) time/auxiliary space, no allocation/callback/clock/publication or retained state.
[[nodiscard]] inline RasterGridPreparation
prepareRasterGrid(Aabb bounds, const GroundBuildSettings& settings) noexcept {
    const double cellSize = static_cast<double>(settings.cellSize);
    const double requestedWidth = std::ceil(static_cast<double>(bounds.size().x) / cellSize);
    const double requestedDepth = std::ceil(static_cast<double>(bounds.size().y) / cellSize);
    if (!std::isfinite(requestedWidth) || !std::isfinite(requestedDepth) || requestedWidth <= 0.0
        || requestedDepth <= 0.0
        || requestedWidth > static_cast<double>(std::numeric_limits<int>::max())
        || requestedDepth > static_cast<double>(std::numeric_limits<int>::max())
        || requestedWidth * requestedDepth > static_cast<double>(settings.maximumCellCount))
        return {GroundBuildStatus::budgetExceeded, 0, 0};
    // Guard the exact float operands before the existing lround -> int primitive.
    // In-range nonnegative float values cannot round beyond this native integer range.
    int unused{};
    if (!nativeIndex(bounds.size().x / settings.cellSize, unused)
        || !nativeIndex(bounds.size().y / settings.cellSize, unused))
        return {};
    const float minimum[3]{bounds.min.x, bounds.min.z, bounds.min.y};
    const float maximum[3]{bounds.max.x, bounds.max.z, bounds.max.y};
    int width{}, depth{};
    rgnGroundBuildCalcGridSize(minimum, maximum, settings.cellSize, &width, &depth);
    if (width <= 0 || depth <= 0)
        return {GroundBuildStatus::budgetExceeded, 0, 0};
    constexpr auto maximumNativeCells =
        std::min(static_cast<std::uint64_t>(std::numeric_limits<int>::max()),
                 static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()
                                            / sizeof(rgnGroundBuildSpan*)));
    // Bound the positive product by division before evaluating it, including on
    // hosts where the pointer-array byte limit is narrower than the int index limit.
    if (static_cast<std::uint64_t>(width) > maximumNativeCells / static_cast<std::uint64_t>(depth))
        return {};
    return {GroundBuildStatus::success, width, depth};
}
} // namespace rgn::ground::build_detail
