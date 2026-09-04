//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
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
#include "ground_builder.h"
#include "ground_builder_mesh_detail_geometry.h"
#include "ground_builder_mesh_internal.h"

#include <cfloat>
#include <cmath>

namespace btsGroundBuildDetailGeometry
{
namespace
{

constexpr int VERTEX_COMPONENT_COUNT = 3;
constexpr int TRIANGLE_COMPONENT_COUNT = 4;

float dot2(const float* first, const float* second) noexcept
{
	return first[0]*second[0] + first[2]*second[2];
}

float distanceSquared2(const float* first, const float* second) noexcept
{
	const float deltaX = second[0] - first[0];
	const float deltaZ = second[2] - first[2];
	return deltaX*deltaX + deltaZ*deltaZ;
}

float pointTriangleDistance(const float* point,
	const float* first,
	const float* second,
	const float* third) noexcept
{
	float edgeA[3]{};
	float edgeB[3]{};
	float pointDelta[3]{};
	btsGroundBuildVsub(edgeA, third, first);
	btsGroundBuildVsub(edgeB, second, first);
	btsGroundBuildVsub(pointDelta, point, first);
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
	return std::sqrt(distanceSquared2(first, second));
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
	btsGroundBuildVsub(secondRelative, second, first);
	btsGroundBuildVsub(thirdRelative, third, first);
	const float cross = cross2(origin, secondRelative, thirdRelative);
	if (std::abs(cross) <= COLLINEAR_EPSILON)
	{
		btsGroundBuildVcopy(center, first);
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
	btsGroundBuildVadd(center, center, first);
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
	interpolation = btsGroundBuildClamp(interpolation, 0.0f, 1.0f);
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
	interpolation = btsGroundBuildClamp(interpolation, 0.0f, 1.0f);
	const float deltaX = start[0] + interpolation*segmentX - point[0];
	const float deltaZ = start[2] + interpolation*segmentZ - point[2];
	return deltaX*deltaX + deltaZ*deltaZ;
}

float pointTriangleMeshDistance(const float* point,
	const float* vertices,
	const int* triangles,
	const int triangleCount) noexcept
{
	using btsGroundBuildMeshInternal::bufferAt;
	float minimumDistance = FLT_MAX;
	for (int i = 0; i < triangleCount; ++i)
	{
		const int* const triangle = bufferAt(triangles, i, TRIANGLE_COMPONENT_COUNT);
		minimumDistance = btsGroundBuildMin(minimumDistance,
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
	using btsGroundBuildMeshInternal::bufferAt;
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
		minimumDistance = btsGroundBuildMin(minimumDistance,
			pointSegmentDistanceSquared2d(point, previousVertex, currentVertex));
	}
	return inside ? -minimumDistance : minimumDistance;
}

} // namespace btsGroundBuildDetailGeometry
