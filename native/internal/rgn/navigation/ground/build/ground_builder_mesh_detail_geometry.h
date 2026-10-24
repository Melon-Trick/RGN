#pragma once

#include <cstdint>

namespace rgnGroundBuildDetailGeometry
{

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
