#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

namespace rgnGroundBuildDetailGeometry
{

inline constexpr auto unsetHeight = std::numeric_limits<std::uint16_t>::max();
struct HeightPatchView {
	std::span<const std::uint16_t> cells;
	int minimumX{};
	int minimumZ{};
	int width{};
	int depth{};
};
struct SampleGridRange {
	int first{};
	int last{}; // Exclusive, including an empty range.
};

// Preserve the existing biased floor and patch-edge projection where defined.
// Nonfinite reciprocal arithmetic is recomputed from the finite coordinate and
// cell size in binary64; bound the patch-relative value before its integer cast.
// Positive extent/storage and finite input are caller contracts. O(1) time/space,
// no allocation, callback, ownership transfer or retained state.
[[nodiscard]] std::optional<int> heightPatchCoordinate(float coordinate, float cellSize,
	float inverseCellSize, int minimum, int extent) noexcept;

// A radius cannot find another cell beyond max(width,depth)-1. Bound ceil(error)
// to that geometric extent BEFORE casting, preserving the original minimum-one
// search when another cell exists. A singleton patch needs no surrounding ring.
// O(1) time/space, no new world setting, work quota or allocation.
[[nodiscard]] std::optional<int> heightSearchRadius(float error, int width, int depth) noexcept;

// Existing binary32 floor/ceil lattice, admitted only if both native int endpoints
// are representable. Refuse without partial output; no new sampling-distance cap.
// O(1) time/auxiliary space, excluding the later grid traversal/storage.
[[nodiscard]] std::optional<SampleGridRange> detailGridRange(float minimum, float maximum,
	float spacing) noexcept;

// Synchronously borrows a rectangular patch, whose declared cells must be present.
// Preserve center-first, nearest Chebyshev ring, strict vertical distance and first
// tie order; no height is the existing unsetHeight value, invalid inputs are nullopt.
// For radius R clipped to patch geometry and K visited in-patch cells: O(1+R+K) time,
// O(1) auxiliary/retained space, no allocation/host callback/reclamation. Ordinary
// center hits are O(1). Clipping each ring avoids the old worst-case O(requestedR^2)
// out-of-patch visits; math-library/environment costs remain. Measurements belong
// to test/benchmarks/reports/ground-detail-height-20261025, not a global CPU claim.
[[nodiscard]] std::optional<std::uint16_t> sampleHeight(const HeightPatchView& patch,
	float x, float y, float z, float cellSize, float inverseCellSize, float cellHeight,
	int radius) noexcept;

// Count edge intervals under the caller's existing vertex capacity. Finite
// deltas, positive finite spacing and a positive interval limit are required;
// refusal leaves no output. Preserve the original binary32 squared length,
// sqrt and division whenever their range is usable. On underflow/overflow,
// recompute the length/ratio in binary64, which contains the full binary32
// input range. Compare to limit-1 BEFORE converting, so neither the cast nor
// its subsequent +1 can overflow. This is an arithmetic/storage contract,
// not a new sampling distance, budget, quality setting or saturation policy.
// Fixed two dimensions: O(1) time and auxiliary memory, no allocation, callback
// or retained state. Math-library costs and subsequent sampling/triangulation
// are excluded; no asymptotic or measured CPU gain is claimed.
[[nodiscard]] inline std::optional<int>
edgeSampleCount(float dx, float dz, float spacing, int limit) noexcept
{
	if (!std::isfinite(dx) || !std::isfinite(dz) || !std::isfinite(spacing)
		|| spacing <= 0 || limit <= 0)
		return std::nullopt;
	const float squared = dx*dx + dz*dz;
	double ratio{};
	if (std::isfinite(squared) && (squared > 0 || (dx == 0 && dz == 0)))
	{
		const float ordinary = std::sqrt(squared)/spacing;
		ratio = std::isfinite(ordinary)
			? static_cast<double>(ordinary)
			: std::hypot(static_cast<double>(dx), static_cast<double>(dz))/static_cast<double>(spacing);
	}
	else
		ratio = std::hypot(static_cast<double>(dx), static_cast<double>(dz))/static_cast<double>(spacing);
	if (ratio >= static_cast<double>(limit-1))
		return limit;
	return 1 + static_cast<int>(ratio);
}

// Deterministic offsets for the builder's two sampling axes. Unsigned mixing keeps the
// existing factors, selects the low16 bits and maps that unit interval to [-1,1]. No world
// setting or RNG state is introduced. Every int input is accepted through the original
// uint32 conversion; results repeat every65536 indices on the supported32-bit-int hosts.
// Each helper takes O(1) time/O(1) auxiliary space and retains nothing; no allocation or
// callback occurs. This is an ownership extraction, with no claimed performance gain.
inline float getJitterX(const int i)
{
	constexpr std::uint32_t HASH_MULTIPLIER = 0x8da6b343U;
	constexpr std::uint32_t HASH_MASK = 0xffffU;
	constexpr float HASH_SCALE = 65535.0f;
	const auto hash = (static_cast<std::uint32_t>(i) * HASH_MULTIPLIER) & HASH_MASK;
	return (static_cast<float>(hash) / HASH_SCALE * 2.0f) - 1.0f;
}

inline float getJitterY(const int i)
{
	constexpr std::uint32_t HASH_MULTIPLIER = 0xd8163841U;
	constexpr std::uint32_t HASH_MASK = 0xffffU;
	constexpr float HASH_SCALE = 65535.0f;
	const auto hash = (static_cast<std::uint32_t>(i) * HASH_MULTIPLIER) & HASH_MASK;
	return (static_cast<float>(hash) / HASH_SCALE * 2.0f) - 1.0f;
}

float cross2(const float* first, const float* second, const float* third) noexcept;
float distance2(const float* first, const float* second) noexcept;
bool circumcircle(const float* first,
	const float* second,
	const float* third,
	float* center,
	float& radius) noexcept;
float pointSegmentDistanceSquared(const float* point,
	const float* start,
	const float* end) noexcept;
float pointSegmentDistanceSquared2d(const float* point,
	const float* start,
	const float* end) noexcept;
float pointTriangleMeshDistance(const float* point,
	const float* vertices,
	const int* triangles,
	int triangleCount) noexcept;
float signedPointPolygonDistanceSquared(int vertexCount,
	const float* vertices,
	const float* point) noexcept;

} // namespace rgnGroundBuildDetailGeometry
