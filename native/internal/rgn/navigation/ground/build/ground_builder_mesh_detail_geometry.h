#pragma once

namespace rgnGroundBuildDetailGeometry
{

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
