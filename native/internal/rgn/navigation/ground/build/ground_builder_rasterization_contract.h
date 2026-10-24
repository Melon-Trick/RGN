#pragma once

#include <algorithm>
#include <cmath>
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
