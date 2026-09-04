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
#include "ground_builder_allocation.h"
#include "ground_builder_axis_aligned_rasterization.h"
#include "ground_builder_assertions.h"

#include <cmath>

namespace
{
constexpr int COMPONENTS_PER_VERTEX = 3;
constexpr int MAX_INPUT_POLYGON_VERTICES = 12;
constexpr int MAX_CLIPPED_POLYGON_VERTICES = 7;
constexpr int CLIPPING_BUFFER_COUNT = 4;


/// Check whether two bounding boxes overlap
///
/// @param[in]	aMin	Min axis extents of bounding box A
/// @param[in]	aMax	Max axis extents of bounding box A
/// @param[in]	bMin	Min axis extents of bounding box B
/// @param[in]	bMax	Max axis extents of bounding box B
/// @returns true if the two bounding boxes overlap.  False otherwise.
bool overlapBounds(const float* aMin, const float* aMax, const float* bMin, const float* bMax)
{
	return
		aMin[0] <= bMax[0] && aMax[0] >= bMin[0] &&
		aMin[1] <= bMax[1] && aMax[1] >= bMin[1] &&
		aMin[2] <= bMax[2] && aMax[2] >= bMin[2];
}

/// Allocates a new span in the heightfield.
/// Use a memory pool and free list to minimize actual allocations.
/// 
/// @param[in]	heightfield		The heightfield
/// @returns A pointer to the allocated or re-used span memory. 
btsGroundBuildSpan* allocSpan(btsGroundBuildHeightfield& heightfield)
{
	// If necessary, allocate new page and update the freelist.
	if (heightfield.freelist == nullptr || heightfield.freelist->next == nullptr)
	{
		// Create new page.
		// Allocate memory for the new pool.
		btsGroundBuildSpanPool* spanPool = static_cast<btsGroundBuildSpanPool*>(btsGroundBuildAlloc(sizeof(btsGroundBuildSpanPool), BTS_GROUND_BUILD_ALLOC_PERM));
		if (spanPool == nullptr)
		{
			return nullptr;
		}

		// Add the pool into the list of pools.
		spanPool->next = heightfield.pools;
		heightfield.pools = spanPool;
		
		// Add new spans to the free list.
		btsGroundBuildSpan* freeList = heightfield.freelist;
		btsGroundBuildSpan* head = &spanPool->items[0];
		btsGroundBuildSpan* it = &spanPool->items[BTS_GROUND_BUILD_SPANS_PER_POOL];
		do
		{
			--it;
			it->next = freeList;
			freeList = it;
		}
		while (it != head);
		heightfield.freelist = it;
	}

	// Pop item from the front of the free list.
	btsGroundBuildSpan* newSpan = heightfield.freelist;
	heightfield.freelist = heightfield.freelist->next;
	return newSpan;
}

/// Releases the memory used by the span back to the heightfield, so it can be re-used for new spans.
/// @param[in]	heightfield		The heightfield.
/// @param[in]	span	A pointer to the span to free
void freeSpan(btsGroundBuildHeightfield& heightfield, btsGroundBuildSpan* span)
{
	if (span == nullptr)
	{
		return;
	}
	// Add the span to the front of the free list.
	span->next = heightfield.freelist;
	heightfield.freelist = span;
}

/// Adds a span to the heightfield.  If the new span overlaps existing spans,
/// it will merge the new span with the existing ones.
///
/// @param[in]	heightfield					Heightfield to add spans to
/// @param[in]	x					The new span's column cell x index
/// @param[in]	z					The new span's column cell z index
/// @param[in]	min					The new span's minimum cell index
/// @param[in]	max					The new span's maximum cell index
/// @param[in]	areaID				The new span's area type ID
/// @param[in]	flagMergeThreshold	How close two spans maximum extents need to be to merge area type IDs
bool addSpan(btsGroundBuildHeightfield& heightfield,
                    const int x, const int z,
                    const unsigned short min, const unsigned short max,
                    const unsigned char areaID, const int flagMergeThreshold)
{
	const int columnIndex = x + z * heightfield.width;
	btsGroundBuildSpan* const onlySpan = heightfield.spans[columnIndex];
	if (onlySpan != nullptr && onlySpan->next == nullptr
		&& onlySpan->smin <= max && onlySpan->smax >= min)
	{
		const unsigned short oldMin = static_cast<unsigned short>(onlySpan->smin);
		const unsigned short oldMax = static_cast<unsigned short>(onlySpan->smax);
		const unsigned char oldArea = static_cast<unsigned char>(onlySpan->area);
		const unsigned short mergedMax = btsGroundBuildMax(oldMax, max);
		unsigned char mergedArea = areaID;
		if (btsGroundBuildAbs(static_cast<int>(mergedMax) - static_cast<int>(oldMax)) <= flagMergeThreshold)
			mergedArea = btsGroundBuildMax(mergedArea, oldArea);
		onlySpan->smin = btsGroundBuildMin(oldMin, min);
		onlySpan->smax = mergedMax;
		onlySpan->area = mergedArea;
		return true;
	}

	// Create the new span.
	btsGroundBuildSpan* newSpan = allocSpan(heightfield);
	if (newSpan == nullptr)
	{
		return false;
	}
	newSpan->smin = min;
	newSpan->smax = max;
	newSpan->area = areaID;
	newSpan->next = nullptr;
	
	btsGroundBuildSpan* previousSpan = nullptr;
	btsGroundBuildSpan* currentSpan = heightfield.spans[columnIndex];
	
	// Insert the new span, possibly merging it with existing spans.
	while (currentSpan != nullptr)
	{
		if (currentSpan->smin > newSpan->smax)
		{
			// Current span is completely after the new span, break.
			break;
		}
		
		if (currentSpan->smax < newSpan->smin)
		{
			// Current span is completely before the new span.  Keep going.
			previousSpan = currentSpan;
			currentSpan = currentSpan->next;
		}
		else
		{
			// The new span overlaps with an existing span.  Merge them.
			if (currentSpan->smin < newSpan->smin)
			{
				newSpan->smin = currentSpan->smin;
			}
			if (currentSpan->smax > newSpan->smax)
			{
				newSpan->smax = currentSpan->smax;
			}
			
			// Merge flags.
			if (btsGroundBuildAbs(static_cast<int>(newSpan->smax) - static_cast<int>(currentSpan->smax)) <= flagMergeThreshold)
			{
				// Higher area ID numbers indicate higher resolution priority.
				newSpan->area = btsGroundBuildMax(newSpan->area, currentSpan->area);
			}
			
			// Remove the current span since it's now merged with newSpan.
			// Keep going because there might be other overlapping spans that also need to be merged.
			btsGroundBuildSpan* next = currentSpan->next;
			freeSpan(heightfield, currentSpan);
			if (previousSpan)
			{
				previousSpan->next = next;
			}
			else
			{
				heightfield.spans[columnIndex] = next;
			}
			currentSpan = next;
		}
	}
	
	// Insert new span after prev
	if (previousSpan != nullptr)
	{
		newSpan->next = previousSpan->next;
		previousSpan->next = newSpan;
	}
	else
	{
		// This span should go before the others in the list
		newSpan->next = heightfield.spans[columnIndex];
		heightfield.spans[columnIndex] = newSpan;
	}

	return true;
}
} // namespace

bool btsGroundBuildAddSpanRectangleUnchecked(btsGroundBuildHeightfield& heightfield,
	int minimumX, int maximumX, int minimumZ, int maximumZ,
	unsigned short minimumHeight, unsigned short maximumHeight,
	unsigned char area, int mergeThreshold)
{
	for (int z = minimumZ; z <= maximumZ; ++z)
		for (int x = minimumX; x <= maximumX; ++x)
			if (!addSpan(heightfield, x, z, minimumHeight, maximumHeight, area, mergeThreshold))
				return false;
	return true;
}
bool btsGroundBuildAddSpan(btsGroundBuildContext* context, btsGroundBuildHeightfield& heightfield,
               const int x, const int z,
               const unsigned short spanMin, const unsigned short spanMax,
               const unsigned char areaID, const int flagMergeThreshold)
{
	btsGroundBuildAssert(context);

	// Span is zero size or inverted size. Ignore.
	if (spanMin >= spanMax)
	{
		context->log(BTS_GROUND_BUILD_LOG_WARNING, "btsGroundBuildAddSpan: Adding a span with zero or negative size. Ignored.");
		return true;
	}

	if (!addSpan(heightfield, x, z, spanMin, spanMax, areaID, flagMergeThreshold))
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildAddSpan: Out of memory.");
		return false;
	}

	return true;
}

enum btsGroundBuildAxis
{
	BTS_GROUND_BUILD_AXIS_X = 0,
	BTS_GROUND_BUILD_AXIS_Y = 1,
	BTS_GROUND_BUILD_AXIS_Z = 2
};

namespace
{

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
void dividePoly(const float* inVerts, int inVertsCount,
                       float* outVerts1, int* outVerts1Count,
                       float* outVerts2, int* outVerts2Count,
                       float axisOffset, btsGroundBuildAxis axis)
{
	btsGroundBuildAssert(inVertsCount <= MAX_INPUT_POLYGON_VERTICES);
	
	// How far positive or negative away from the separating axis is each vertex.
	float inVertAxisDelta[MAX_INPUT_POLYGON_VERTICES]{};
	for (int inVert = 0; inVert < inVertsCount; ++inVert)
	{
		inVertAxisDelta[inVert] = axisOffset
			- btsGroundBuildTupleAt(inVerts, inVert, COMPONENTS_PER_VERTEX)[axis];
	}

	int poly1Vert = 0;
	int poly2Vert = 0;
	for (int inVertA = 0, inVertB = inVertsCount - 1; inVertA < inVertsCount; inVertB = inVertA, ++inVertA)
	{
		const float* vertexA = btsGroundBuildTupleAt(inVerts, inVertA, COMPONENTS_PER_VERTEX);
		const float* vertexB = btsGroundBuildTupleAt(inVerts, inVertB, COMPONENTS_PER_VERTEX);
		// If the two vertices are on the same side of the separating axis
		bool sameSide = (inVertAxisDelta[inVertA] >= 0) == (inVertAxisDelta[inVertB] >= 0);

		if (!sameSide)
		{
			float s = inVertAxisDelta[inVertB] / (inVertAxisDelta[inVertB] - inVertAxisDelta[inVertA]);
			float* intersection = btsGroundBuildTupleAt(outVerts1, poly1Vert, COMPONENTS_PER_VERTEX);
			intersection[0] = vertexB[0] + (vertexA[0] - vertexB[0]) * s;
			intersection[1] = vertexB[1] + (vertexA[1] - vertexB[1]) * s;
			intersection[2] = vertexB[2] + (vertexA[2] - vertexB[2]) * s;
			btsGroundBuildVcopy(btsGroundBuildTupleAt(outVerts2, poly2Vert, COMPONENTS_PER_VERTEX), intersection);
			poly1Vert++;
			poly2Vert++;
			
			// add the inVertA point to the right polygon. Do NOT add points that are on the dividing line
			// since these were already added above
			if (inVertAxisDelta[inVertA] > 0)
			{
				btsGroundBuildVcopy(btsGroundBuildTupleAt(outVerts1, poly1Vert, COMPONENTS_PER_VERTEX), vertexA);
				poly1Vert++;
			}
			else if (inVertAxisDelta[inVertA] < 0)
			{
				btsGroundBuildVcopy(btsGroundBuildTupleAt(outVerts2, poly2Vert, COMPONENTS_PER_VERTEX), vertexA);
				poly2Vert++;
			}
		}
		else
		{
			// add the inVertA point to the right polygon. Addition is done even for points on the dividing line
			if (inVertAxisDelta[inVertA] >= 0)
			{
				btsGroundBuildVcopy(btsGroundBuildTupleAt(outVerts1, poly1Vert, COMPONENTS_PER_VERTEX), vertexA);
				poly1Vert++;
				if (inVertAxisDelta[inVertA] != 0)
				{
					continue;
				}
			}
			btsGroundBuildVcopy(btsGroundBuildTupleAt(outVerts2, poly2Vert, COMPONENTS_PER_VERTEX), vertexA);
			poly2Vert++;
		}
	}

	*outVerts1Count = poly1Vert;
	*outVerts2Count = poly2Vert;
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
/// @returns true if the operation completes successfully.  false if there was an error adding spans to the heightfield.
bool rasterizeTri(const float* v0, const float* v1, const float* v2,
                         const unsigned char areaID, btsGroundBuildHeightfield& heightfield,
                         const float* heightfieldBBMin, const float* heightfieldBBMax,
                         const float cellSize, const float inverseCellSize, const float inverseCellHeight,
                         const int flagMergeThreshold)
{
	// Calculate the bounding box of the triangle.
	float triBBMin[3];
	btsGroundBuildVcopy(triBBMin, v0);
	btsGroundBuildVmin(triBBMin, v1);
	btsGroundBuildVmin(triBBMin, v2);

	float triBBMax[3];
	btsGroundBuildVcopy(triBBMax, v0);
	btsGroundBuildVmax(triBBMax, v1);
	btsGroundBuildVmax(triBBMax, v2);

	// If the triangle does not touch the bounding box of the heightfield, skip the triangle.
	if (!overlapBounds(triBBMin, triBBMax, heightfieldBBMin, heightfieldBBMax))
	{
		return true;
	}

	const int w = heightfield.width;
	const int h = heightfield.height;
	const float by = heightfieldBBMax[1] - heightfieldBBMin[1];

	// Calculate the footprint of the triangle on the grid's z-axis
	int z0 = static_cast<int>((triBBMin[2] - heightfieldBBMin[2]) * inverseCellSize);
	int z1 = static_cast<int>((triBBMax[2] - heightfieldBBMin[2]) * inverseCellSize);

	// use -1 rather than 0 to cut the polygon properly at the start of the tile
	z0 = btsGroundBuildClamp(z0, -1, h - 1);
	z1 = btsGroundBuildClamp(z1, 0, h - 1);

	// Clip the triangle into all grid cells it touches.
	constexpr int CLIPPING_BUFFER_WIDTH = MAX_CLIPPED_POLYGON_VERTICES * COMPONENTS_PER_VERTEX;
	float buf[CLIPPING_BUFFER_WIDTH * CLIPPING_BUFFER_COUNT]{};
	float* in = btsGroundBuildTupleAt(buf, 0, CLIPPING_BUFFER_WIDTH);
	float* inRow = btsGroundBuildTupleAt(buf, 1, CLIPPING_BUFFER_WIDTH);
	float* p1 = btsGroundBuildTupleAt(buf, 2, CLIPPING_BUFFER_WIDTH);
	float* p2 = btsGroundBuildTupleAt(buf, 3, CLIPPING_BUFFER_WIDTH);

	btsGroundBuildVcopy(btsGroundBuildTupleAt(in, 0, COMPONENTS_PER_VERTEX), v0);
	btsGroundBuildVcopy(btsGroundBuildTupleAt(in, 1, COMPONENTS_PER_VERTEX), v1);
	btsGroundBuildVcopy(btsGroundBuildTupleAt(in, 2, COMPONENTS_PER_VERTEX), v2);
	int nvRow = 0;
	int nvIn = 3;

	for (int z = z0; z <= z1; ++z)
	{
		// Clip polygon to row. Store the remaining polygon as well
		const float cellZ = heightfieldBBMin[2] + static_cast<float>(z) * cellSize;
		dividePoly(in, nvIn, inRow, &nvRow, p1, &nvIn, cellZ + cellSize, BTS_GROUND_BUILD_AXIS_Z);
		btsGroundBuildSwap(in, p1);
		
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
			const float xCoordinate = btsGroundBuildTupleAt(inRow, vert, COMPONENTS_PER_VERTEX)[0];
			if (minX > xCoordinate)
			{
				minX = xCoordinate;
			}
			if (maxX < xCoordinate)
			{
				maxX = xCoordinate;
			}
		}
		int x0 = static_cast<int>((minX - heightfieldBBMin[0]) * inverseCellSize);
		int x1 = static_cast<int>((maxX - heightfieldBBMin[0]) * inverseCellSize);
		if (x1 < 0 || x0 >= w)
		{
			continue;
		}
		x0 = btsGroundBuildClamp(x0, -1, w - 1);
		x1 = btsGroundBuildClamp(x1, 0, w - 1);

		int nv = 0;
		int nv2 = nvRow;

		for (int x = x0; x <= x1; ++x)
		{
			// Clip polygon to column. store the remaining polygon as well
			const float cx = heightfieldBBMin[0] + static_cast<float>(x) * cellSize;
			dividePoly(inRow, nv2, p1, &nv, p2, &nv2, cx + cellSize, BTS_GROUND_BUILD_AXIS_X);
			btsGroundBuildSwap(inRow, p2);
			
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
				const float height = btsGroundBuildTupleAt(p1, vert, COMPONENTS_PER_VERTEX)[1];
				spanMin = btsGroundBuildMin(spanMin, height);
				spanMax = btsGroundBuildMax(spanMax, height);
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
			const unsigned short spanMinCellIndex = static_cast<unsigned short>(btsGroundBuildClamp(static_cast<int>(std::floor(spanMin * inverseCellHeight)), 0, BTS_GROUND_BUILD_SPAN_MAX_HEIGHT));
			const unsigned short spanMaxCellIndex = static_cast<unsigned short>(btsGroundBuildClamp(static_cast<int>(std::ceil(spanMax * inverseCellHeight)), static_cast<int>(spanMinCellIndex) + 1, BTS_GROUND_BUILD_SPAN_MAX_HEIGHT));

			if (!addSpan(heightfield, x, z, spanMinCellIndex, spanMaxCellIndex, areaID, flagMergeThreshold))
			{
				return false;
			}
		}
	}

	return true;
}
} // namespace

bool btsGroundBuildRasterizeTriangle(btsGroundBuildContext* context,
                         const float* v0, const float* v1, const float* v2,
                         const unsigned char areaID, btsGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	btsGroundBuildAssert(context != nullptr);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);

	// Rasterize the single triangle.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	if (!rasterizeTri(v0, v1, v2, areaID, heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold))
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildRasterizeTriangle: Out of memory.");
		return false;
	}

	return true;
}

bool btsGroundBuildRasterizeTriangles(btsGroundBuildContext* context,
                          const float* verts,
                          const int* tris, const unsigned char* triAreaIDs, const int numTris,
                          btsGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	btsGroundBuildAssert(context != nullptr);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);
	
	// Rasterize the triangles.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	for (int triIndex = 0; triIndex < numTris; ++triIndex)
	{
		const int* triangle = btsGroundBuildTupleAt(tris, triIndex, 3);
		const float* v0 = btsGroundBuildTupleAt(verts, triangle[0], 3);
		const float* v1 = btsGroundBuildTupleAt(verts, triangle[1], 3);
		const float* v2 = btsGroundBuildTupleAt(verts, triangle[2], 3);
		const int rasterized = btsGroundBuildRasterizeAxisAlignedGeometry(*context,
			verts, triangle, &triAreaIDs[triIndex], numTris - triIndex,
			heightfield, inverseCellSize, inverseCellHeight, flagMergeThreshold);
		if (rasterized < 0)
			return false;
		if (rasterized > 0)
		{
			triIndex += rasterized - 1;
			continue;
		}
		if (!rasterizeTri(v0, v1, v2, triAreaIDs[triIndex], heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold))
		{
			context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildRasterizeTriangles: Out of memory.");
			return false;
		}
	}

	return true;
}

bool btsGroundBuildRasterizeTriangles(btsGroundBuildContext* context,
                          const float* verts,
                          const unsigned short* tris, const unsigned char* triAreaIDs, const int numTris,
                          btsGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	btsGroundBuildAssert(context != nullptr);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);

	// Rasterize the triangles.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	for (int triIndex = 0; triIndex < numTris; ++triIndex)
	{
		const unsigned short* triangle = btsGroundBuildTupleAt(tris, triIndex, 3);
		const float* v0 = btsGroundBuildTupleAt(verts, triangle[0], 3);
		const float* v1 = btsGroundBuildTupleAt(verts, triangle[1], 3);
		const float* v2 = btsGroundBuildTupleAt(verts, triangle[2], 3);
		if (!rasterizeTri(v0, v1, v2, triAreaIDs[triIndex], heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold))
		{
			context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildRasterizeTriangles: Out of memory.");
			return false;
		}
	}

	return true;
}

bool btsGroundBuildRasterizeTriangles(btsGroundBuildContext* context,
                          const float* verts, const unsigned char* triAreaIDs, const int numTris,
                          btsGroundBuildHeightfield& heightfield, const int flagMergeThreshold)
{
	btsGroundBuildAssert(context != nullptr);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_RASTERIZE_TRIANGLES);
	
	// Rasterize the triangles.
	const float inverseCellSize = 1.0f / heightfield.cs;
	const float inverseCellHeight = 1.0f / heightfield.ch;
	for (int triIndex = 0; triIndex < numTris; ++triIndex)
	{
		const float* triangle = btsGroundBuildTupleAt(verts, triIndex, 9);
		const float* v0 = btsGroundBuildTupleAt(triangle, 0, 3);
		const float* v1 = btsGroundBuildTupleAt(triangle, 1, 3);
		const float* v2 = btsGroundBuildTupleAt(triangle, 2, 3);
		if (!rasterizeTri(v0, v1, v2, triAreaIDs[triIndex], heightfield, heightfield.bmin, heightfield.bmax, heightfield.cs, inverseCellSize, inverseCellHeight, flagMergeThreshold))
		{
			context->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildRasterizeTriangles: Out of memory.");
			return false;
		}
	}

	return true;
}
