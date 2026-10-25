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
#include "ground_builder.h"
#include "ground_builder_rasterization_contract.h"
#include "ground_builder_axis_aligned_rasterization.h"
#include "ground_builder_assertions.h"
#include "ground_builder_span.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <rgn/framework/math/binary32_plane_intersection.h>

namespace rgnGroundBuildRasterizationDetail {
namespace {
using rgn::framework_detail::Binary32PlaneIntersection;

bool appendPoint(HorizontalPolygon& output, const float* point) noexcept {
    if (output.count && samePoint(output.vertices.data() + static_cast<std::ptrdiff_t>(output.count - 1) * 3, point))
        return true;
    if (output.count == maximumClippedVertices)
        return false;
    std::copy_n(point, 3, output.vertices.data() + static_cast<std::ptrdiff_t>(output.count) * 3);
    ++output.count;
    return true;
}

std::optional<std::array<float, 3>>
intersectionPoint(const float* prior, const float* current, int axis, float plane,
                  const Binary32PlaneIntersection& construction) noexcept {
    std::array<float, 3> point{};
    for (int component = 0; component < 3; ++component) {
        if (component == axis) {
            point[static_cast<std::size_t>(component)] = plane;
            continue;
        }
        const auto value = construction.coordinate(prior[axis], current[axis], prior[component], current[component], plane);
        if (!value)
            return std::nullopt;
        point[static_cast<std::size_t>(component)] = *value;
    }
    return point;
}

std::optional<HorizontalPolygon>
clipPlane(const HorizontalPolygon& polygon, int axis, float plane, bool lower,
          const Binary32PlaneIntersection& construction) noexcept {
    HorizontalPolygon output;
    for (int i = 0, previous = polygon.count - 1; i < polygon.count; previous = i++) {
        const auto* current = polygon.vertices.data() + static_cast<std::ptrdiff_t>(i) * 3;
        const auto* prior = polygon.vertices.data() + static_cast<std::ptrdiff_t>(previous) * 3;
        const bool inside = lower ? current[axis] >= plane : current[axis] <= plane;
        const bool priorInside = lower ? prior[axis] >= plane : prior[axis] <= plane;
        if (inside != priorInside) {
            const auto point = intersectionPoint(prior, current, axis, plane, construction);
            if (!point || !appendPoint(output, point->data()))
                return std::nullopt;
        }
        if (inside && !appendPoint(output, current))
            return std::nullopt;
    }
    if (output.count > 1 && samePoint(output.vertices.data(), output.vertices.data() + static_cast<std::ptrdiff_t>(output.count - 1) * 3))
        --output.count;
    return output;
}
} // namespace

std::optional<HorizontalPolygon>
prepareHorizontalTriangle(const float* a, const float* b, const float* c,
                          const float* minimum, const float* maximum) noexcept {
    HorizontalPolygon polygon;
    for (const auto* point : {a, b, c}) {
        for (int axis = 0; axis < 3; ++axis) {
            if (!std::isfinite(point[axis]))
                return std::nullopt;
            polygon.vertices[static_cast<std::size_t>(polygon.count) * 3 + static_cast<std::size_t>(axis)] = point[axis];
        }
        ++polygon.count;
    }
    bool outside{};
    for (int axis : {0, 2}) {
        if (!std::isfinite(minimum[axis]) || !std::isfinite(maximum[axis]) || minimum[axis] > maximum[axis])
            return std::nullopt;
        for (int i = 0; i < polygon.count; ++i) {
            const auto value = polygon.vertices[static_cast<std::size_t>(i) * 3 + static_cast<std::size_t>(axis)];
            outside |= value < minimum[axis] || value > maximum[axis];
        }
    }
    if (!outside)
        return polygon;
    const auto construction = Binary32PlaneIntersection::admit();
    if (!construction)
        return std::nullopt;
    for (int axis : {0, 2}) {
        for (bool lower : {true, false}) {
            const auto clipped = clipPlane(polygon, axis, lower ? minimum[axis] : maximum[axis], lower, *construction);
            if (!clipped)
                return std::nullopt;
            polygon = *clipped;
            if (polygon.count < 3)
                return polygon;
        }
    }
    return polygon;
}
} // namespace rgnGroundBuildRasterizationDetail

namespace
{
constexpr int COMPONENTS_PER_VERTEX = 3;
constexpr int MAX_INPUT_POLYGON_VERTICES = 12;
constexpr int MAX_CLIPPED_POLYGON_VERTICES = rgnGroundBuildRasterizationDetail::maximumClippedVertices;
constexpr int CLIPPING_BUFFER_COUNT = 4;


enum rgnGroundBuildAxis
{
	RGN_GROUND_BUILD_AXIS_X = 0,
	RGN_GROUND_BUILD_AXIS_Y = 1,
	RGN_GROUND_BUILD_AXIS_Z = 2
};


/// Divides a convex polygon of max 12 vertices into two convex polygons
/// across a separating axis.
/// 
/// @param[in]	inVerts			The input polygon vertices
/// @param[in]	inVertsCount	The number of input polygon vertices
/// @param[out]	outVerts1		Resulting polygon 1's vertices
/// @param[out]	outVerts1Count	The number of resulting polygon 1 vertices
/// @param[out]	outVerts2		Resulting polygon 2's vertices
/// @param[out]	outVerts2Count	The number of resulting polygon 2 vertices
/// @param[in]	axisOffset		THe offset along the specified axis
/// @param[in]	axis			The separating axis
bool dividePoly(const float* inVerts, int inVertsCount,
                       float* outVerts1, int* outVerts1Count,
                       float* outVerts2, int* outVerts2Count,
                       float axisOffset, rgnGroundBuildAxis axis)
{
	rgnGroundBuildAssert(inVertsCount <= MAX_INPUT_POLYGON_VERTICES);
	
	// How far positive or negative away from the separating axis is each vertex.
	float inVertAxisDelta[MAX_INPUT_POLYGON_VERTICES]{};
	for (int inVert = 0; inVert < inVertsCount; ++inVert)
	{
		inVertAxisDelta[inVert] = axisOffset
			- rgnGroundBuildTupleAt(inVerts, inVert, COMPONENTS_PER_VERTEX)[axis];
	}

	int poly1Vert = 0;
	int poly2Vert = 0;
	const auto append = [](float* output, int& count, const float* point) {
		if (count == MAX_CLIPPED_POLYGON_VERTICES)
			return false;
		rgnGroundBuildVcopy(rgnGroundBuildTupleAt(output, count, COMPONENTS_PER_VERTEX), point);
		++count;
		return true;
	};
	for (int inVertA = 0, inVertB = inVertsCount - 1; inVertA < inVertsCount; inVertB = inVertA, ++inVertA)
	{
		const float* vertexA = rgnGroundBuildTupleAt(inVerts, inVertA, COMPONENTS_PER_VERTEX);
		const float* vertexB = rgnGroundBuildTupleAt(inVerts, inVertB, COMPONENTS_PER_VERTEX);
		// If the two vertices are on the same side of the separating axis
		bool sameSide = (inVertAxisDelta[inVertA] >= 0) == (inVertAxisDelta[inVertB] >= 0);

		if (!sameSide)
		{
			float s = inVertAxisDelta[inVertB] / (inVertAxisDelta[inVertB] - inVertAxisDelta[inVertA]);
			float intersection[COMPONENTS_PER_VERTEX]{};
			intersection[0] = vertexB[0] + (vertexA[0] - vertexB[0]) * s;
			intersection[1] = vertexB[1] + (vertexA[1] - vertexB[1]) * s;
			intersection[2] = vertexB[2] + (vertexA[2] - vertexB[2]) * s;
			if (!append(outVerts1, poly1Vert, intersection) || !append(outVerts2, poly2Vert, intersection))
				return false;
			
			// add the inVertA point to the right polygon. Do NOT add points that are on the dividing line
			// since these were already added above
			if (inVertAxisDelta[inVertA] > 0)
			{
				if (!append(outVerts1, poly1Vert, vertexA))
					return false;
			}
			else if (inVertAxisDelta[inVertA] < 0)
			{
				if (!append(outVerts2, poly2Vert, vertexA))
					return false;
			}
		}
		else
		{
			// add the inVertA point to the right polygon. Addition is done even for points on the dividing line
			if (inVertAxisDelta[inVertA] >= 0)
			{
				if (!append(outVerts1, poly1Vert, vertexA))
					return false;
				if (inVertAxisDelta[inVertA] != 0)
				{
					continue;
				}
			}
			if (!append(outVerts2, poly2Vert, vertexA))
				return false;
		}
	}

	*outVerts1Count = poly1Vert;
	*outVerts2Count = poly2Vert;
	return true;
}

///	Rasterize a single triangle to the heightfield.
///
///	This code is extremely hot, so much care should be given to maintaining maximum perf here.
/// 
/// @param[in] 	v0					Triangle vertex 0
/// @param[in] 	v1					Triangle vertex 1
/// @param[in] 	v2					Triangle vertex 2
/// @param[in] 	areaID				The area ID to assign to the rasterized spans
/// @param[in] 	heightfield			Heightfield to rasterize into
/// @param[in] 	heightfieldBBMin	The min extents of the heightfield bounding box
/// @param[in] 	heightfieldBBMax	The max extents of the heightfield bounding box
/// @param[in] 	cellSize			The x and z axis size of a voxel in the heightfield
/// @param[in] 	inverseCellSize		1 / cellSize
/// @param[in] 	inverseCellHeight	1 / cellHeight
/// @param[in] 	flagMergeThreshold	The threshold in which area flags will be merged 
/// @returns Typed success, unrepresentable geometry, or span-allocation failure.
rgnGroundBuildRasterizationStatus rasterizeTri(const float* v0, const float* v1, const float* v2,
                         const unsigned char areaID, rgnGroundBuildHeightfield& heightfield,
                         const float* heightfieldBBMin, const float* heightfieldBBMax,
                         const float cellSize, const float inverseCellSize, const float inverseCellHeight,
                         const int flagMergeThreshold)
{
	// Calculate the bounding box of the triangle.
	float triBBMin[3];
	rgnGroundBuildVcopy(triBBMin, v0);
	rgnGroundBuildVmin(triBBMin, v1);
	rgnGroundBuildVmin(triBBMin, v2);

	float triBBMax[3];
	rgnGroundBuildVcopy(triBBMax, v0);
	rgnGroundBuildVmax(triBBMax, v1);
	rgnGroundBuildVmax(triBBMax, v2);

	// If the triangle does not touch the bounding box of the heightfield, skip the triangle.
	if (!rgnGroundBuildRasterizationDetail::overlapBounds(triBBMin, triBBMax, heightfieldBBMin, heightfieldBBMax))
	{
		return rgnGroundBuildRasterizationStatus::success;
	}

	const int w = heightfield.width;
	const int h = heightfield.height;
	const float by = heightfieldBBMax[1] - heightfieldBBMin[1];

	const auto prepared = rgnGroundBuildRasterizationDetail::prepareHorizontalTriangle(v0, v1, v2, heightfieldBBMin, heightfieldBBMax);
	if (!prepared)
		return rgnGroundBuildRasterizationStatus::invalidInput;
	if (prepared->count < 3)
		return rgnGroundBuildRasterizationStatus::success;
	float minimumZ = prepared->vertices[2], maximumZ = minimumZ;
	for (int i = 1; i < prepared->count; ++i)
	{
		minimumZ = rgnGroundBuildMin(minimumZ, prepared->vertices[static_cast<std::size_t>(i) * 3 + 2]);
		maximumZ = rgnGroundBuildMax(maximumZ, prepared->vertices[static_cast<std::size_t>(i) * 3 + 2]);
	}
	using rgnGroundBuildRasterizationDetail::prepareCellIndex;
	const auto firstZ = prepareCellIndex(minimumZ, heightfieldBBMin[2], cellSize, inverseCellSize, -1, h - 1);
	const auto lastZ = prepareCellIndex(maximumZ, heightfieldBBMin[2], cellSize, inverseCellSize, 0, h - 1);
	if (!firstZ || !lastZ)
		return rgnGroundBuildRasterizationStatus::invalidInput;
	const int z0 = *firstZ, z1 = *lastZ;

	// Clip the triangle into all grid cells it touches.
	constexpr int CLIPPING_BUFFER_WIDTH = MAX_CLIPPED_POLYGON_VERTICES * COMPONENTS_PER_VERTEX;
	float buf[CLIPPING_BUFFER_WIDTH * CLIPPING_BUFFER_COUNT]{};
	float* in = rgnGroundBuildTupleAt(buf, 0, CLIPPING_BUFFER_WIDTH);
	float* inRow = rgnGroundBuildTupleAt(buf, 1, CLIPPING_BUFFER_WIDTH);
	float* p1 = rgnGroundBuildTupleAt(buf, 2, CLIPPING_BUFFER_WIDTH);
	float* p2 = rgnGroundBuildTupleAt(buf, 3, CLIPPING_BUFFER_WIDTH);

	std::copy_n(prepared->vertices.data(), prepared->count * COMPONENTS_PER_VERTEX, in);
	int nvRow = 0;
	int nvIn = prepared->count;

	for (int z = z0; z <= z1; ++z)
	{
		// Clip polygon to row. Store the remaining polygon as well
		const float cellZ = heightfieldBBMin[2] + static_cast<float>(z) * cellSize;
		if (!dividePoly(in, nvIn, inRow, &nvRow, p1, &nvIn, cellZ + cellSize, RGN_GROUND_BUILD_AXIS_Z))
			return rgnGroundBuildRasterizationStatus::invalidInput;
		rgnGroundBuildSwap(in, p1);
		
		if (nvRow < 3)
		{
			continue;
		}
		if (z < 0)
		{
			continue;
		}
		
		// find X-axis bounds of the row
		float minX = inRow[0];
		float maxX = inRow[0];
		for (int vert = 1; vert < nvRow; ++vert)
		{
			const float xCoordinate = rgnGroundBuildTupleAt(inRow, vert, COMPONENTS_PER_VERTEX)[0];
			if (minX > xCoordinate)
			{
				minX = xCoordinate;
			}
			if (maxX < xCoordinate)
			{
				maxX = xCoordinate;
			}
		}
		const auto firstX = prepareCellIndex(minX, heightfieldBBMin[0], cellSize, inverseCellSize, -1, w - 1);
		const auto lastX = prepareCellIndex(maxX, heightfieldBBMin[0], cellSize, inverseCellSize, 0, w - 1);
		if (!firstX || !lastX)
			return rgnGroundBuildRasterizationStatus::invalidInput;
		const int x0 = *firstX, x1 = *lastX;

		int nv = 0;
		int nv2 = nvRow;

		for (int x = x0; x <= x1; ++x)
		{
			// Clip polygon to column. store the remaining polygon as well
			const float cx = heightfieldBBMin[0] + static_cast<float>(x) * cellSize;
			if (!dividePoly(inRow, nv2, p1, &nv, p2, &nv2, cx + cellSize, RGN_GROUND_BUILD_AXIS_X))
				return rgnGroundBuildRasterizationStatus::invalidInput;
			rgnGroundBuildSwap(inRow, p2);
			
			if (nv < 3)
			{
				continue;
			}
			if (x < 0)
			{
				continue;
			}
			
			// Calculate min and max of the span.
			float spanMin = p1[1];
			float spanMax = p1[1];
			for (int vert = 1; vert < nv; ++vert)
			{
				const float height = rgnGroundBuildTupleAt(p1, vert, COMPONENTS_PER_VERTEX)[1];
				spanMin = rgnGroundBuildMin(spanMin, height);
				spanMax = rgnGroundBuildMax(spanMax, height);
			}
			spanMin -= heightfieldBBMin[1];
			spanMax -= heightfieldBBMin[1];
			
			// Skip the span if it's completely outside the heightfield bounding box
			if (spanMax < 0.0f)
			{
				continue;
			}
			if (spanMin > by)
			{
				continue;
			}
			
			// Clamp the span to the heightfield bounding box.
			if (spanMin < 0.0f)
			{
				spanMin = 0;
			}
			if (spanMax > by)
			{
				spanMax = by;
			}

			// Snap the span to the heightfield height grid.
			const auto encoded = rgnGroundBuildRasterizationDetail::prepareSpan(
				spanMin, spanMax, inverseCellHeight);
			if (!encoded)
				return rgnGroundBuildRasterizationStatus::invalidInput;

			if (!rgnGroundBuildAddSpanUnchecked(
					heightfield, x, z, encoded->minimum, encoded->maximum, areaID, flagMergeThreshold))
			{
				return rgnGroundBuildRasterizationStatus::allocationFailure;
			}
		}
	}

	return rgnGroundBuildRasterizationStatus::success;
}
} // namespace

rgnGroundBuildRasterizationStatus rgnGroundBuildRasterizeTriangle(rgnGroundBuildContext* context,
                         const float* v0, const float* v1, const float* v2,
                         const unsigned char areaID, rgnGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	rgnGroundBuildAssert(context != nullptr);

	rgnGroundBuildScopedTimer timer(context, RGN_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);

	// Rasterize the single triangle.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	const auto result = rasterizeTri(v0, v1, v2, areaID, heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold);
	if (result != rgnGroundBuildRasterizationStatus::success)
	{
		context->log(RGN_GROUND_BUILD_LOG_ERROR,
			result == rgnGroundBuildRasterizationStatus::invalidInput
				? "rgnGroundBuildRasterizeTriangle: Geometry cannot be represented on the voxel grid."
				: "rgnGroundBuildRasterizeTriangle: Out of memory.");
		return result;
	}

	return rgnGroundBuildRasterizationStatus::success;
}

rgnGroundBuildRasterizationStatus rgnGroundBuildRasterizeTriangles(rgnGroundBuildContext* context,
                          const float* verts,
                          const int* tris, const unsigned char* triAreaIDs, const int numTris,
                          rgnGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	rgnGroundBuildAssert(context != nullptr);

	rgnGroundBuildScopedTimer timer(context, RGN_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);
	
	// Rasterize the triangles.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	for (int triIndex = 0; triIndex < numTris; ++triIndex)
	{
		const int* triangle = rgnGroundBuildTupleAt(tris, triIndex, 3);
		const float* v0 = rgnGroundBuildTupleAt(verts, triangle[0], 3);
		const float* v1 = rgnGroundBuildTupleAt(verts, triangle[1], 3);
		const float* v2 = rgnGroundBuildTupleAt(verts, triangle[2], 3);
		const auto rasterized = rgnGroundBuildRasterizeAxisAlignedGeometry(*context,
			verts, triangle, &triAreaIDs[triIndex], numTris - triIndex,
			heightfield, inverseCellSize, inverseCellHeight, flagMergeThreshold);
		if (rasterized.status != rgnGroundBuildRasterizationStatus::success)
			return rasterized.status;
		if (rasterized.triangles > 0)
		{
			triIndex += rasterized.triangles - 1;
			continue;
		}
		const auto result = rasterizeTri(v0, v1, v2, triAreaIDs[triIndex], heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold);
		if (result != rgnGroundBuildRasterizationStatus::success)
		{
			context->log(RGN_GROUND_BUILD_LOG_ERROR,
				result == rgnGroundBuildRasterizationStatus::invalidInput
					? "rgnGroundBuildRasterizeTriangles: Geometry cannot be represented on the voxel grid."
					: "rgnGroundBuildRasterizeTriangles: Out of memory.");
			return result;
		}
	}

	return rgnGroundBuildRasterizationStatus::success;
}

rgnGroundBuildRasterizationStatus rgnGroundBuildRasterizeTriangles(rgnGroundBuildContext* context,
                          const float* verts,
                          const unsigned short* tris, const unsigned char* triAreaIDs, const int numTris,
                          rgnGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	rgnGroundBuildAssert(context != nullptr);

	rgnGroundBuildScopedTimer timer(context, RGN_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);

	// Rasterize the triangles.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	for (int triIndex = 0; triIndex < numTris; ++triIndex)
	{
		const unsigned short* triangle = rgnGroundBuildTupleAt(tris, triIndex, 3);
		const float* v0 = rgnGroundBuildTupleAt(verts, triangle[0], 3);
		const float* v1 = rgnGroundBuildTupleAt(verts, triangle[1], 3);
		const float* v2 = rgnGroundBuildTupleAt(verts, triangle[2], 3);
		const auto result = rasterizeTri(v0, v1, v2, triAreaIDs[triIndex], heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold);
		if (result != rgnGroundBuildRasterizationStatus::success)
		{
			context->log(RGN_GROUND_BUILD_LOG_ERROR,
				result == rgnGroundBuildRasterizationStatus::invalidInput
					? "rgnGroundBuildRasterizeTriangles: Geometry cannot be represented on the voxel grid."
					: "rgnGroundBuildRasterizeTriangles: Out of memory.");
			return result;
		}
	}

	return rgnGroundBuildRasterizationStatus::success;
}

rgnGroundBuildRasterizationStatus rgnGroundBuildRasterizeTriangles(rgnGroundBuildContext* context,
                          const float* verts, const unsigned char* triAreaIDs, const int numTris,
                          rgnGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	rgnGroundBuildAssert(context != nullptr);

	rgnGroundBuildScopedTimer timer(context, RGN_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);
	
	// Rasterize the triangles.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	for (int triIndex = 0; triIndex < numTris; ++triIndex)
	{
		const float* triangle = rgnGroundBuildTupleAt(verts, triIndex, 9);
		const float* v0 = rgnGroundBuildTupleAt(triangle, 0, 3);
		const float* v1 = rgnGroundBuildTupleAt(triangle, 1, 3);
		const float* v2 = rgnGroundBuildTupleAt(triangle, 2, 3);
		const auto result = rasterizeTri(v0, v1, v2, triAreaIDs[triIndex], heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold);
		if (result != rgnGroundBuildRasterizationStatus::success)
		{
			context->log(RGN_GROUND_BUILD_LOG_ERROR,
				result == rgnGroundBuildRasterizationStatus::invalidInput
					? "rgnGroundBuildRasterizeTriangles: Geometry cannot be represented on the voxel grid."
					: "rgnGroundBuildRasterizeTriangles: Out of memory.");
			return result;
		}
	}

	return rgnGroundBuildRasterizationStatus::success;
}
