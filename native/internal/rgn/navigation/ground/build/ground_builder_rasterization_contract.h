#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

// Existing voxel encoding limits, not navigation defaults or caller quotas.
// Preserve the private 13-bit domain while sharing its preparation across all
// triangle/quad/box producers. Span storage/layout is unchanged.
static const int RGN_GROUND_BUILD_SPAN_HEIGHT_BITS = 13;
static const int RGN_GROUND_BUILD_SPAN_MAX_HEIGHT =
    static_cast<int>((1U << static_cast<unsigned int>(RGN_GROUND_BUILD_SPAN_HEIGHT_BITS)) - 1U);

enum class rgnGroundBuildRasterizationStatus {
    success,
    invalidInput,
    allocationFailure,
};

// Synchronous optional fast-path result. Zero consumed triangles means that the
// ordinary producer still owns this geometry, not a retry or a budget renewal.
// Failure can leave a private heightfield prefix; no failed candidate is public.
struct rgnGroundBuildRasterizationProgress {
    rgnGroundBuildRasterizationStatus status{rgnGroundBuildRasterizationStatus::success};
    int triangles{};
};

namespace rgnGroundBuildRasterizationDetail {
// A convex triangle cut by four horizontal rectangle halfplanes has at most
// 3+4 vertices. This is a geometry/storage invariant, not a navigation budget.
inline constexpr int maximumClippedVertices = 3 + 4;
struct HorizontalPolygon {
    std::array<float, static_cast<std::size_t>(maximumClippedVertices) * 3> vertices{};
    int count{};
};

// Preserve ordinary binary32 subtraction/product/truncation, but bound the
// value BEFORE its integer conversion. Nonfinite intermediate arithmetic uses
// binary64 division of the original finite operands; the complete binary32
// input exponent range fits binary64 here. Limits come from the actual grid.
// O(1) time/auxiliary space, no allocation/callback/retention or policy default.
[[nodiscard]] inline std::optional<int>
prepareCellIndex(float coordinate, float origin, float cellSize, float inverseCellSize,
                 int minimum, int maximum) noexcept {
    if (!std::isfinite(coordinate) || !std::isfinite(origin) || !std::isfinite(cellSize)
        || cellSize <= 0 || std::isnan(inverseCellSize) || inverseCellSize <= 0 || minimum > maximum)
        return std::nullopt;
    const float scaled = (coordinate - origin) * inverseCellSize;
    if (std::isfinite(scaled)) {
        if (scaled <= static_cast<float>(minimum))
            return minimum;
        if (scaled >= static_cast<float>(maximum))
            return maximum;
        return static_cast<int>(scaled);
    }
    const double wide = (static_cast<double>(coordinate) - static_cast<double>(origin))
                        / static_cast<double>(cellSize);
    if (wide <= minimum)
        return minimum;
    if (wide >= maximum)
        return maximum;
    return static_cast<int>(wide);
}

inline bool samePoint(const float* a, const float* b) noexcept {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

// Prepare source geometry in the requested horizontal domain before the hot
// per-cell traversal. In-domain triangles retain their exact input bits. Outside
// geometry uses the shared certified segment/plane construction, not a scene
// scale threshold or a saturation. Outputs are bounded and private on failure.
// Four planes and <=7 vertices: O(1) time/space per triangle, with the numeric
// primitive's bounded exact-fallback cost. No heap/host callback or retained
// state; cell traversal, span merging/allocation and reclamation are excluded.
// This establishes range/precision, not an asymptotic or measured CPU gain.
[[nodiscard]] std::optional<HorizontalPolygon>
prepareHorizontalTriangle(const float* a, const float* b, const float* c,
                          const float* minimum, const float* maximum) noexcept;

struct EncodedSpan {
    std::uint16_t minimum{};
    std::uint16_t maximum{};
};

// Pure preparation after clipping to the requested world bounds. Preserve the
// existing binary32 product, floor/ceil and one-voxel minimum thickness. Refuse
// non-finite/unrepresentable results BEFORE any floating-to-integer conversion;
// never saturate geometry to the encoding ceiling. Unused tall world bounds do
// not impose a global height limit: only spans actually emitted are checked.
// O(1) time and auxiliary/retained space per span; no callback, allocation, clock
// or output mutation. Caller traversal, span allocation/merging and reclamation
// are excluded. This replaces two copies of the same quantization, not a claimed
// asymptotic or CPU improvement. Ordinary encodable results retain their values.
[[nodiscard]] inline std::optional<EncodedSpan>
prepareSpan(float minimum, float maximum, float inverseCellHeight) noexcept {
    if (!std::isfinite(minimum) || !std::isfinite(maximum)
        || !std::isfinite(inverseCellHeight) || minimum < 0 || maximum < minimum
        || inverseCellHeight <= 0)
        return std::nullopt;
    const float lower = std::floor(minimum * inverseCellHeight);
    const float upper = std::ceil(maximum * inverseCellHeight);
    if (!std::isfinite(lower) || !std::isfinite(upper)
        || lower >= static_cast<float>(RGN_GROUND_BUILD_SPAN_MAX_HEIGHT)
        || upper > static_cast<float>(RGN_GROUND_BUILD_SPAN_MAX_HEIGHT))
        return std::nullopt;
    return EncodedSpan{static_cast<std::uint16_t>(lower),
                       static_cast<std::uint16_t>(std::max(upper, lower + 1.F))};
}
} // namespace rgnGroundBuildRasterizationDetail
