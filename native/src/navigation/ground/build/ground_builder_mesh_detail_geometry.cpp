//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include <rgn/navigation/ground/ground_vector_math.h>
#include "ground_builder.h"
#include "ground_builder_mesh_detail_geometry.h"
#include "ground_builder_mesh_internal.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace rgnGroundBuildDetailGeometry
{
std::optional<int> heightPatchCoordinate(float coordinate, float cellSize,
	float inverseCellSize, int minimum, int extent) noexcept
{
	if (!std::isfinite(coordinate) || !std::isfinite(cellSize) || cellSize <= 0
		|| std::isnan(inverseCellSize) || inverseCellSize <= 0 || extent <= 0)
		return std::nullopt;
	// Existing quantized-cell rounding convention, formerly duplicated in getHeight.
	// Keep its binary32 value/order: this extraction does not choose a new tolerance.
	constexpr float HEIGHT_CELL_ROUNDING_BIAS = 0.01F;
	const float ordinary = std::floor(coordinate*inverseCellSize + HEIGHT_CELL_ROUNDING_BIAS);
	const double grid = std::isfinite(ordinary) ? static_cast<double>(ordinary)
		: std::floor(static_cast<double>(coordinate)/static_cast<double>(cellSize)
			+ static_cast<double>(HEIGHT_CELL_ROUNDING_BIAS));
	const double local = grid-static_cast<double>(minimum);
	if (local <= 0)
		return 0;
	if (local >= static_cast<double>(extent-1))
		return extent-1;
	return static_cast<int>(local);
}

std::optional<int> heightSearchRadius(float error, int width, int depth) noexcept
{
	if (!std::isfinite(error) || error < 0 || width <= 0 || depth <= 0)
		return std::nullopt;
	const int useful = std::max(width,depth)-1;
	const float requested = std::ceil(error);
	if (static_cast<double>(requested) >= static_cast<double>(useful))
		return useful;
	return std::max(1,static_cast<int>(requested));
}

std::optional<SampleGridRange> detailGridRange(float minimum, float maximum, float spacing) noexcept
{
	if (!std::isfinite(minimum) || !std::isfinite(maximum) || minimum > maximum
		|| !std::isfinite(spacing) || spacing <= 0)
		return std::nullopt;
	const float first = std::floor(minimum/spacing), last = std::ceil(maximum/spacing);
	const auto representable = [](float value) {
		return std::isfinite(value)
			&& static_cast<double>(value) >= static_cast<double>(std::numeric_limits<int>::min())
			&& static_cast<double>(value) <= static_cast<double>(std::numeric_limits<int>::max());
	};
	if (!representable(first) || !representable(last))
		return std::nullopt;
	return SampleGridRange{static_cast<int>(first),static_cast<int>(last)};
}

std::optional<std::uint16_t> sampleHeight(const HeightPatchView& patch,
	float x, float y, float z, float cellSize, float inverseCellSize, float cellHeight,
	int radius) noexcept
{
	if (patch.width <= 0 || patch.depth <= 0 || radius < 0 || !std::isfinite(y)
		|| !std::isfinite(cellHeight) || cellHeight <= 0
		|| static_cast<std::uint64_t>(patch.width)*static_cast<std::uint64_t>(patch.depth)
			> patch.cells.size())
		return std::nullopt;
	const auto ix = heightPatchCoordinate(x,cellSize,inverseCellSize,patch.minimumX,patch.width);
	const auto iz = heightPatchCoordinate(z,cellSize,inverseCellSize,patch.minimumZ,patch.depth);
	if (!ix || !iz)
		return std::nullopt;
	const auto at = [&](std::int64_t nx, std::int64_t nz) {
		return patch.cells[static_cast<std::size_t>(nx)
			+ static_cast<std::size_t>(nz)*static_cast<std::size_t>(patch.width)];
	};
	std::uint16_t height = at(*ix,*iz);
	if (height != unsetHeight)
		return height;
	float minimumDistance = FLT_MAX;
	const auto visit = [&](std::int64_t nx, std::int64_t nz) {
		const auto candidate = at(nx,nz);
		if (candidate != unsetHeight) {
			const float distance = std::abs(static_cast<float>(candidate)*cellHeight-y);
			if (distance < minimumDistance) {
				height = candidate;
				minimumDistance = distance;
			}
		}
	};
	const std::int64_t cx = *ix, cz = *iz, xmax = patch.width-1, zmax = patch.depth-1;
	const int lastRing = std::min(radius,std::max(patch.width,patch.depth)-1);
	for (int ring = 1; ring <= lastRing; ++ring) {
		const std::int64_t r = ring;
		// Match the old spiral: right upward, top leftward, left downward,
		// bottom rightward. Each clipped endpoint is int64, including offsets
		// beyond an int32 patch; only actual cells reach the span accessor.
		if (cx+r <= xmax)
			for (auto nz = std::max(cz+1-r,std::int64_t{0}); nz <= std::min(cz+r,zmax); ++nz)
				visit(cx+r,nz);
		if (cz+r <= zmax)
			for (auto nx = std::min(cx+r-1,xmax); nx >= std::max(cx-r,std::int64_t{0}); --nx)
				visit(nx,cz+r);
		if (cx-r >= 0)
			for (auto nz = std::min(cz+r-1,zmax); nz >= std::max(cz-r,std::int64_t{0}); --nz)
				visit(cx-r,nz);
		if (cz-r >= 0)
			for (auto nx = std::max(cx+1-r,std::int64_t{0}); nx <= std::min(cx+r,xmax); ++nx)
				visit(nx,cz-r);
		if (height != unsetHeight)
			break;
	}
	return height;
}

namespace
{

constexpr int VERTEX_COMPONENT_COUNT = 3;
constexpr int TRIANGLE_COMPONENT_COUNT = 4;

float dot2(const float* first, const float* second) noexcept
{
	return first[0]*second[0] + first[2]*second[2];
}

float pointTriangleDistance(const float* point,
	const float* first,
	const float* second,
	const float* third) noexcept
{
	float edgeA[3]{};
	float edgeB[3]{};
	float pointDelta[3]{};
	rgnGroundBuildVsub(edgeA, third, first);
	rgnGroundBuildVsub(edgeB, second, first);
	rgnGroundBuildVsub(pointDelta, point, first);
	const float dot00 = dot2(edgeA, edgeA);
	const float dot01 = dot2(edgeA, edgeB);
	const float dot02 = dot2(edgeA, pointDelta);
	const float dot11 = dot2(edgeB, edgeB);
	const float dot12 = dot2(edgeB, pointDelta);
	const float denominator = dot00 * dot11 - dot01 * dot01;
	if (std::abs(denominator) <= 1e-12f)
		return FLT_MAX;
	const float inverseDenominator = 1.0f / denominator;
	const float u = (dot11 * dot02 - dot01 * dot12) * inverseDenominator;
	const float v = (dot00 * dot12 - dot01 * dot02) * inverseDenominator;
	constexpr float BARYCENTRIC_EPSILON = 1e-4f;
	if (u < -BARYCENTRIC_EPSILON || v < -BARYCENTRIC_EPSILON
		|| u + v > 1.0f + BARYCENTRIC_EPSILON)
	{
		return FLT_MAX;
	}
	const float height = first[1] + edgeA[1]*u + edgeB[1]*v;
	return std::abs(height-point[1]);
}

} // namespace

float cross2(const float* first, const float* second, const float* third) noexcept
{
	const float firstX = second[0] - first[0];
	const float firstZ = second[2] - first[2];
	const float secondX = third[0] - first[0];
	const float secondZ = third[2] - first[2];
	return firstX * secondZ - firstZ * secondX;
}

float distance2(const float* first, const float* second) noexcept
{
	return std::sqrt(rgn::ground_detail::distanceSquaredXZ(first, second));
}

bool circumcircle(const float* first,
	const float* second,
	const float* third,
	float* center,
	float& radius) noexcept
{
	constexpr float COLLINEAR_EPSILON = 1e-6f;
	const float origin[3]{};
	float secondRelative[3]{};
	float thirdRelative[3]{};
	rgnGroundBuildVsub(secondRelative, second, first);
	rgnGroundBuildVsub(thirdRelative, third, first);
	const float cross = cross2(origin, secondRelative, thirdRelative);
	if (std::abs(cross) <= COLLINEAR_EPSILON)
	{
		rgnGroundBuildVcopy(center, first);
		radius = 0.0f;
		return false;
	}

	const float originSquared = dot2(origin, origin);
	const float secondSquared = dot2(secondRelative, secondRelative);
	const float thirdSquared = dot2(thirdRelative, thirdRelative);
	center[0] = (originSquared*(secondRelative[2]-thirdRelative[2])
		+ secondSquared*(thirdRelative[2]-origin[2])
		+ thirdSquared*(origin[2]-secondRelative[2])) / (2.0f*cross);
	center[1] = 0.0f;
	center[2] = (originSquared*(thirdRelative[0]-secondRelative[0])
		+ secondSquared*(origin[0]-thirdRelative[0])
		+ thirdSquared*(secondRelative[0]-origin[0])) / (2.0f*cross);
	radius = distance2(center, origin);
	rgnGroundBuildVadd(center, center, first);
	return true;
}

float pointSegmentDistanceSquared(const float* point,
	const float* start,
	const float* end) noexcept
{
	const float segmentX = end[0] - start[0];
	const float segmentY = end[1] - start[1];
	const float segmentZ = end[2] - start[2];
	const float pointX = point[0] - start[0];
	const float pointY = point[1] - start[1];
	const float pointZ = point[2] - start[2];
	const float lengthSquared = segmentX*segmentX + segmentY*segmentY + segmentZ*segmentZ;
	float interpolation = lengthSquared > 0.0f
		? (segmentX*pointX + segmentY*pointY + segmentZ*pointZ) / lengthSquared
		: 0.0f;
	interpolation = rgnGroundBuildClamp(interpolation, 0.0f, 1.0f);
	const float deltaX = start[0] + interpolation*segmentX - point[0];
	const float deltaY = start[1] + interpolation*segmentY - point[1];
	const float deltaZ = start[2] + interpolation*segmentZ - point[2];
	return deltaX*deltaX + deltaY*deltaY + deltaZ*deltaZ;
}

float pointSegmentDistanceSquared2d(const float* point,
	const float* start,
	const float* end) noexcept
{
	const float segmentX = end[0] - start[0];
	const float segmentZ = end[2] - start[2];
	const float pointX = point[0] - start[0];
	const float pointZ = point[2] - start[2];
	const float lengthSquared = segmentX*segmentX + segmentZ*segmentZ;
	float interpolation = lengthSquared > 0.0f
		? (segmentX*pointX + segmentZ*pointZ) / lengthSquared
		: 0.0f;
	interpolation = rgnGroundBuildClamp(interpolation, 0.0f, 1.0f);
	const float deltaX = start[0] + interpolation*segmentX - point[0];
	const float deltaZ = start[2] + interpolation*segmentZ - point[2];
	return deltaX*deltaX + deltaZ*deltaZ;
}

float pointTriangleMeshDistance(const float* point,
	const float* vertices,
	const int* triangles,
	const int triangleCount) noexcept
{
	using rgnGroundBuildMeshInternal::bufferAt;
	float minimumDistance = FLT_MAX;
	for (int i = 0; i < triangleCount; ++i)
	{
		const int* const triangle = bufferAt(triangles, i, TRIANGLE_COMPONENT_COUNT);
		minimumDistance = rgnGroundBuildMin(minimumDistance,
			pointTriangleDistance(point,
				bufferAt(vertices, triangle[0], VERTEX_COMPONENT_COUNT),
				bufferAt(vertices, triangle[1], VERTEX_COMPONENT_COUNT),
				bufferAt(vertices, triangle[2], VERTEX_COMPONENT_COUNT)));
	}
	return minimumDistance == FLT_MAX ? -1.0f : minimumDistance;
}

float signedPointPolygonDistanceSquared(const int vertexCount,
	const float* vertices,
	const float* point) noexcept
{
	using rgnGroundBuildMeshInternal::bufferAt;
	float minimumDistance = FLT_MAX;
	bool inside = false;
	for (int current = 0, previous = vertexCount-1;
		current < vertexCount;
		previous = current++)
	{
		const float* const currentVertex = bufferAt(vertices, current, VERTEX_COMPONENT_COUNT);
		const float* const previousVertex = bufferAt(vertices, previous, VERTEX_COMPONENT_COUNT);
		if ((currentVertex[2] > point[2]) != (previousVertex[2] > point[2])
			&& point[0] < (previousVertex[0]-currentVertex[0]) * (point[2]-currentVertex[2])
				/ (previousVertex[2]-currentVertex[2]) + currentVertex[0])
		{
			inside = !inside;
		}
		minimumDistance = rgnGroundBuildMin(minimumDistance,
			pointSegmentDistanceSquared2d(point, previousVertex, currentVertex));
	}
	return inside ? -minimumDistance : minimumDistance;
}

} // namespace rgnGroundBuildDetailGeometry
