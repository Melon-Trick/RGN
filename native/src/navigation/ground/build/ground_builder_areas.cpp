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
#include "ground_builder_assertions.h"

#include <string.h> // for memcpy and memset

/// Sorts the given data in-place using insertion sort.
///
/// @param	data		The data to sort
/// @param	dataLength	The number of elements in @p data
static void insertSort(unsigned char* data, const int dataLength)
{
	for (int valueIndex = 1; valueIndex < dataLength; valueIndex++)
	{
		const unsigned char value = data[valueIndex];
		int insertionIndex;
		for (insertionIndex = valueIndex - 1; insertionIndex >= 0 && data[insertionIndex] > value; insertionIndex--)
		{
			// Shift over values
			data[insertionIndex + 1] = data[insertionIndex];
		}
		
		// Insert the value in sorted order.
		data[insertionIndex + 1] = value;
	}
}

/// Checks if a point is contained within a polygon
///
/// @param[in]	numVerts	Number of vertices in the polygon
/// @param[in]	verts		The polygon vertices
/// @param[in]	point		The point to check
/// @returns true if the point lies within the polygon, false otherwise.
static bool pointInPoly(int numVerts, const float* verts, const float* point)
{
	bool inPoly = false;
	for (int i = 0, j = numVerts - 1; i < numVerts; j = i++)
	{
		const float* vi = &verts[i * 3];
		const float* vj = &verts[j * 3];

		if ((vi[2] > point[2]) == (vj[2] > point[2]))
		{
			continue;
		}

		if (point[0] >= (vj[0] - vi[0]) * (point[2] - vi[2]) / (vj[2] - vi[2]) + vi[0])
		{
			continue;
		}
		inPoly = !inPoly;
	}
	return inPoly;
}

bool btsGroundBuildErodeWalkableArea(btsGroundBuildContext* context, const int erosionRadius, btsGroundBuildCompactHeightfield& compactHeightfield)
{
	btsGroundBuildAssert(context != NULL);

	const int xSize = compactHeightfield.width;
	const int zSize = compactHeightfield.height;
	const int& zStride = xSize; // For readability

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_ERODE_AREA);

	unsigned char* distanceToBoundary = static_cast<unsigned char*>(btsGroundBuildAlloc(sizeof(unsigned char) * compactHeightfield.spanCount,
	                                                            BTS_GROUND_BUILD_ALLOC_TEMP));
	if (!distanceToBoundary)
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "erodeWalkableArea: Out of memory 'dist' (%d).", compactHeightfield.spanCount);
		return false;
	}
	memset(distanceToBoundary, 0xff, sizeof(unsigned char) * compactHeightfield.spanCount);
	
	// Mark boundary cells.
	for (int z = 0; z < zSize; ++z)
	{
		for (int x = 0; x < xSize; ++x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			for (int spanIndex = static_cast<int>(cell.index), maxSpanIndex = (cell.index + cell.count); spanIndex < maxSpanIndex; ++spanIndex)
			{
				if (compactHeightfield.areas[spanIndex] == BTS_GROUND_BUILD_NULL_AREA)
				{
					distanceToBoundary[spanIndex] = 0;
					continue;
				}
				const btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

				// Check that there is a non-null adjacent span in each of the 4 cardinal directions.
				int neighborCount = 0;
				for (int direction = 0; direction < 4; ++direction)
				{
					const int neighborConnection = btsGroundBuildGetCon(span, direction);
					if (neighborConnection == BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						break;
					}
					
					const int neighborX = x + btsGroundBuildGetDirOffsetX(direction);
					const int neighborZ = z + btsGroundBuildGetDirOffsetZ(direction);
					const int neighborSpanIndex = static_cast<int>(compactHeightfield.cells[neighborX + neighborZ * zStride].index) + neighborConnection;
					
					if (compactHeightfield.areas[neighborSpanIndex] == BTS_GROUND_BUILD_NULL_AREA)
					{
						break;
					}
					neighborCount++;
				}
				
				// At least one missing neighbour, so this is a boundary cell.
				if (neighborCount != 4)
				{
					distanceToBoundary[spanIndex] = 0;
				}
			}
		}
	}
	
	unsigned char newDistance;
	
	// Pass 1
	for (int z = 0; z < zSize; ++z)
	{
		for (int x = 0; x < xSize; ++x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			const int maxSpanIndex = (cell.index + cell.count);
			for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex; ++spanIndex)
			{
				const btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

				if (btsGroundBuildGetCon(span, 0) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (-1,0)
					const int aX = x + btsGroundBuildGetDirOffsetX(0);
					const int aY = z + btsGroundBuildGetDirOffsetZ(0);
					const int aIndex = static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index) + btsGroundBuildGetCon(span, 0);
					const btsGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
					newDistance = static_cast<unsigned char>(btsGroundBuildMin(static_cast<int>(distanceToBoundary[aIndex]) + 2, 255));
					if (newDistance < distanceToBoundary[spanIndex])
					{
						distanceToBoundary[spanIndex] = newDistance;
					}

					// (-1,-1)
					if (btsGroundBuildGetCon(aSpan, 3) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int bX = aX + btsGroundBuildGetDirOffsetX(3);
						const int bY = aY + btsGroundBuildGetDirOffsetZ(3);
						const int bIndex = static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index) + btsGroundBuildGetCon(aSpan, 3);
						newDistance = static_cast<unsigned char>(btsGroundBuildMin(static_cast<int>(distanceToBoundary[bIndex]) + 3, 255));
						if (newDistance < distanceToBoundary[spanIndex])
						{
							distanceToBoundary[spanIndex] = newDistance;
						}
					}
				}
				if (btsGroundBuildGetCon(span, 3) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (0,-1)
					const int aX = x + btsGroundBuildGetDirOffsetX(3);
					const int aY = z + btsGroundBuildGetDirOffsetZ(3);
					const int aIndex = static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index) + btsGroundBuildGetCon(span, 3);
					const btsGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
					newDistance = static_cast<unsigned char>(btsGroundBuildMin(static_cast<int>(distanceToBoundary[aIndex]) + 2, 255));
					if (newDistance < distanceToBoundary[spanIndex])
					{
						distanceToBoundary[spanIndex] = newDistance;
					}

					// (1,-1)
					if (btsGroundBuildGetCon(aSpan, 2) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int bX = aX + btsGroundBuildGetDirOffsetX(2);
						const int bY = aY + btsGroundBuildGetDirOffsetZ(2);
						const int bIndex = static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index) + btsGroundBuildGetCon(aSpan, 2);
						newDistance = static_cast<unsigned char>(btsGroundBuildMin(static_cast<int>(distanceToBoundary[bIndex]) + 3, 255));
						if (newDistance < distanceToBoundary[spanIndex])
						{
							distanceToBoundary[spanIndex] = newDistance;
						}
					}
				}
			}
		}
	}

	// Pass 2
	for (int z = zSize - 1; z >= 0; --z)
	{
		for (int x = xSize - 1; x >= 0; --x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			const int maxSpanIndex = (cell.index + cell.count);
			for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex; ++spanIndex)
			{
				const btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

				if (btsGroundBuildGetCon(span, 2) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (1,0)
					const int aX = x + btsGroundBuildGetDirOffsetX(2);
					const int aY = z + btsGroundBuildGetDirOffsetZ(2);
					const int aIndex = static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index) + btsGroundBuildGetCon(span, 2);
					const btsGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
                    newDistance = static_cast<unsigned char>(
                        btsGroundBuildMin(static_cast<int>(distanceToBoundary[aIndex]) + 2, 255));
                    if (newDistance < distanceToBoundary[spanIndex])
					{
						distanceToBoundary[spanIndex] = newDistance;
					}

					// (1,1)
					if (btsGroundBuildGetCon(aSpan, 1) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int bX = aX + btsGroundBuildGetDirOffsetX(1);
						const int bY = aY + btsGroundBuildGetDirOffsetZ(1);
						const int bIndex = static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index) + btsGroundBuildGetCon(aSpan, 1);
                        newDistance = static_cast<unsigned char>(
                            btsGroundBuildMin(static_cast<int>(distanceToBoundary[bIndex]) + 3, 255));
                        if (newDistance < distanceToBoundary[spanIndex])
						{
							distanceToBoundary[spanIndex] = newDistance;
						}
					}
				}
				if (btsGroundBuildGetCon(span, 1) != BTS_GROUND_BUILD_NOT_CONNECTED)
				{
					// (0,1)
					const int aX = x + btsGroundBuildGetDirOffsetX(1);
					const int aY = z + btsGroundBuildGetDirOffsetZ(1);
					const int aIndex = static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index) + btsGroundBuildGetCon(span, 1);
					const btsGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
                    newDistance = static_cast<unsigned char>(
                        btsGroundBuildMin(static_cast<int>(distanceToBoundary[aIndex]) + 2, 255));
                    if (newDistance < distanceToBoundary[spanIndex])
					{
						distanceToBoundary[spanIndex] = newDistance;
					}

					// (-1,1)
					if (btsGroundBuildGetCon(aSpan, 0) != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int bX = aX + btsGroundBuildGetDirOffsetX(0);
						const int bY = aY + btsGroundBuildGetDirOffsetZ(0);
						const int bIndex = static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index) + btsGroundBuildGetCon(aSpan, 0);
                        newDistance = static_cast<unsigned char>(
                            btsGroundBuildMin(static_cast<int>(distanceToBoundary[bIndex]) + 3, 255));
                        if (newDistance < distanceToBoundary[spanIndex])
						{
							distanceToBoundary[spanIndex] = newDistance;
						}
					}
				}
			}
		}
	}

	const unsigned char minBoundaryDistance = static_cast<unsigned char>(erosionRadius * 2);
	for (int spanIndex = 0; spanIndex < compactHeightfield.spanCount; ++spanIndex)
	{
		if (distanceToBoundary[spanIndex] < minBoundaryDistance)
		{
			compactHeightfield.areas[spanIndex] = BTS_GROUND_BUILD_NULL_AREA;
		}
	}

	btsGroundBuildFree(distanceToBoundary);
	
	return true;
}

bool btsGroundBuildMedianFilterWalkableArea(btsGroundBuildContext* context, btsGroundBuildCompactHeightfield& compactHeightfield)
{
	btsGroundBuildAssert(context);
	
	const int xSize = compactHeightfield.width;
	const int zSize = compactHeightfield.height;
	const int zStride = xSize; // For readability

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_MEDIAN_AREA);

	unsigned char* areas = static_cast<unsigned char*>(btsGroundBuildAlloc(sizeof(unsigned char) * compactHeightfield.spanCount, BTS_GROUND_BUILD_ALLOC_TEMP));
	if (!areas)
	{
		context->log(BTS_GROUND_BUILD_LOG_ERROR, "medianFilterWalkableArea: Out of memory 'areas' (%d).",
		             compactHeightfield.spanCount);
		return false;
	}
	memset(areas, 0xff, sizeof(unsigned char) * compactHeightfield.spanCount);

	for (int z = 0; z < zSize; ++z)
	{
		for (int x = 0; x < xSize; ++x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			const int maxSpanIndex = (cell.index + cell.count);
			for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex; ++spanIndex)
			{
				const btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];
				if (compactHeightfield.areas[spanIndex] == BTS_GROUND_BUILD_NULL_AREA)
				{
					areas[spanIndex] = compactHeightfield.areas[spanIndex];
					continue;
				}

				unsigned char neighborAreas[9];
				for (int neighborIndex = 0; neighborIndex < 9; ++neighborIndex)
				{
					neighborAreas[neighborIndex] = compactHeightfield.areas[spanIndex];
				}

				for (int dir = 0; dir < 4; ++dir)
				{
					if (btsGroundBuildGetCon(span, dir) == BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						continue;
					}
					
					const int aX = x + btsGroundBuildGetDirOffsetX(dir);
					const int aZ = z + btsGroundBuildGetDirOffsetZ(dir);
					const int aIndex = static_cast<int>(compactHeightfield.cells[aX + aZ * zStride].index) + btsGroundBuildGetCon(span, dir);
					if (compactHeightfield.areas[aIndex] != BTS_GROUND_BUILD_NULL_AREA)
					{
						neighborAreas[dir * 2 + 0] = compactHeightfield.areas[aIndex];
					}

					const btsGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
					const int dir2 = (dir + 1) & 0x3;
					const int neighborConnection2 = btsGroundBuildGetCon(aSpan, dir2);
					if (neighborConnection2 != BTS_GROUND_BUILD_NOT_CONNECTED)
					{
						const int bX = aX + btsGroundBuildGetDirOffsetX(dir2);
						const int bZ = aZ + btsGroundBuildGetDirOffsetZ(dir2);
						const int bIndex = static_cast<int>(compactHeightfield.cells[bX + bZ * zStride].index) + neighborConnection2;
						if (compactHeightfield.areas[bIndex] != BTS_GROUND_BUILD_NULL_AREA)
						{
							neighborAreas[dir * 2 + 1] = compactHeightfield.areas[bIndex];
						}
					}
				}
				insertSort(neighborAreas, 9);
				areas[spanIndex] = neighborAreas[4];
			}
		}
	}

	memcpy(compactHeightfield.areas, areas, sizeof(unsigned char) * compactHeightfield.spanCount);

	btsGroundBuildFree(areas);

	return true;
}

void btsGroundBuildMarkBoxArea(btsGroundBuildContext* context, const float* boxMinBounds, const float* boxMaxBounds, unsigned char areaId,
                   btsGroundBuildCompactHeightfield& compactHeightfield)
{
	btsGroundBuildAssert(context);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_MARK_BOX_AREA);

	const int xSize = compactHeightfield.width;
	const int zSize = compactHeightfield.height;
	const int zStride = xSize; // For readability

	// Find the footprint of the box area in grid cell coordinates. 
	int minX = static_cast<int>((boxMinBounds[0] - compactHeightfield.bmin[0]) / compactHeightfield.cs);
	int minY = static_cast<int>((boxMinBounds[1] - compactHeightfield.bmin[1]) / compactHeightfield.ch);
	int minZ = static_cast<int>((boxMinBounds[2] - compactHeightfield.bmin[2]) / compactHeightfield.cs);
	int maxX = static_cast<int>((boxMaxBounds[0] - compactHeightfield.bmin[0]) / compactHeightfield.cs);
	int maxY = static_cast<int>((boxMaxBounds[1] - compactHeightfield.bmin[1]) / compactHeightfield.ch);
	int maxZ = static_cast<int>((boxMaxBounds[2] - compactHeightfield.bmin[2]) / compactHeightfield.cs);

	// Early-out if the box is outside the bounds of the grid.
	if (maxX < 0) { return; }
	if (minX >= xSize) { return; }
	if (maxZ < 0) { return; }
	if (minZ >= zSize) { return; }

	// Clamp relevant bound coordinates to the grid.
	if (minX < 0) { minX = 0; }
	if (maxX >= xSize) { maxX = xSize - 1; }
	if (minZ < 0) { minZ = 0; }
	if (maxZ >= zSize) { maxZ = zSize - 1; }

	// Mark relevant cells.
	for (int z = minZ; z <= maxZ; ++z)
	{
		for (int x = minX; x <= maxX; ++x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			const int maxSpanIndex = (cell.index + cell.count);
			for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex; ++spanIndex)
			{
				btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

				// Skip if the span is outside the box extents.
				if (static_cast<int>(span.y) < minY || static_cast<int>(span.y) > maxY)
				{
					continue;
				}

				// Skip if the span has been removed.
				if (compactHeightfield.areas[spanIndex] == BTS_GROUND_BUILD_NULL_AREA)
				{
					continue;
				}

				// Mark the span.
				compactHeightfield.areas[spanIndex] = areaId;
			}
		}
	}
}

void btsGroundBuildMarkConvexPolyArea(btsGroundBuildContext* context, const float* verts, const int numVerts,
						  const float minY, const float maxY, unsigned char areaId,
						  btsGroundBuildCompactHeightfield& compactHeightfield)
{
	btsGroundBuildAssert(context);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_MARK_CONVEXPOLY_AREA);

	const int xSize = compactHeightfield.width;
	const int zSize = compactHeightfield.height;
	const int zStride = xSize; // For readability

	// Compute the bounding box of the polygon
	float bmin[3];
	float bmax[3];
	btsGroundBuildVcopy(bmin, verts);
	btsGroundBuildVcopy(bmax, verts);
	for (int i = 1; i < numVerts; ++i)
	{
		btsGroundBuildVmin(bmin, &verts[i * 3]);
		btsGroundBuildVmax(bmax, &verts[i * 3]);
	}
	bmin[1] = minY;
	bmax[1] = maxY;

	// Compute the grid footprint of the polygon 
	int minx = static_cast<int>((bmin[0] - compactHeightfield.bmin[0]) / compactHeightfield.cs);
	int miny = static_cast<int>((bmin[1] - compactHeightfield.bmin[1]) / compactHeightfield.ch);
	int minz = static_cast<int>((bmin[2] - compactHeightfield.bmin[2]) / compactHeightfield.cs);
	int maxx = static_cast<int>((bmax[0] - compactHeightfield.bmin[0]) / compactHeightfield.cs);
	int maxy = static_cast<int>((bmax[1] - compactHeightfield.bmin[1]) / compactHeightfield.ch);
	int maxz = static_cast<int>((bmax[2] - compactHeightfield.bmin[2]) / compactHeightfield.cs);

	// Early-out if the polygon lies entirely outside the grid.
	if (maxx < 0) { return; }
    if (minx >= xSize) { return; }
    if (maxz < 0) { return; }
    if (minz >= zSize) { return; }

	// Clamp the polygon footprint to the grid
    if (minx < 0) { minx = 0; }
    if (maxx >= xSize) { maxx = xSize - 1; }
    if (minz < 0) { minz = 0; }
    if (maxz >= zSize) { maxz = zSize - 1; }

	for (int z = minz; z <= maxz; ++z)
	{
		for (int x = minx; x <= maxx; ++x)
		{
			const float point[] = {
				compactHeightfield.bmin[0] + (static_cast<float>(x) + 0.5f) * compactHeightfield.cs,
				0,
				compactHeightfield.bmin[2] + (static_cast<float>(z) + 0.5f) * compactHeightfield.cs
			};
			// Polygon membership is a property of the xz cell, not of each vertical span.
			// Reject the complete column before walking its compact span range.
			if (!pointInPoly(numVerts, verts, point))
				continue;

			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			const int maxSpanIndex = (cell.index + cell.count);
			for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex; ++spanIndex)
			{
				btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

				// Skip if span is removed.
				if (compactHeightfield.areas[spanIndex] == BTS_GROUND_BUILD_NULL_AREA)
				{
					continue;
				}

				// Skip if y extents don't overlap.
				if (static_cast<int>(span.y) < miny || static_cast<int>(span.y) > maxy)
				{
					continue;
				}

				compactHeightfield.areas[spanIndex] = areaId;
			}
		}
	}
}

static const float EPSILON = 1e-6f;

/// Normalizes the vector if the length is greater than zero.
/// If the magnitude is zero, the vector is unchanged.
/// @param[in,out]	v	The vector to normalize. [(x, y, z)]
static void btsGroundBuildVsafeNormalize(float* v)
{
	const float sqMag = btsGroundBuildSqr(v[0]) + btsGroundBuildSqr(v[1]) + btsGroundBuildSqr(v[2]);
	if (sqMag > EPSILON)
	{
		const float inverseMag = 1.0f / btsGroundBuildSqrt(sqMag);
		v[0] *= inverseMag;
		v[1] *= inverseMag;
		v[2] *= inverseMag;
	}
}

int btsGroundBuildOffsetPoly(const float* verts, const int numVerts, const float offset, float* outVerts, const int maxOutVerts)
{
	// Defines the limit at which a miter becomes a bevel.
	// Similar in behavior to https://developer.mozilla.org/en-US/docs/Web/SVG/Attribute/stroke-miterlimit
	const float MITER_LIMIT = 1.20f;

	int numOutVerts = 0;

	for (int vertIndex = 0; vertIndex < numVerts; vertIndex++)
	{
        // Grab three vertices of the polygon.
		const int vertIndexA = (vertIndex + numVerts - 1) % numVerts;
		const int vertIndexB = vertIndex;
		const int vertIndexC = (vertIndex + 1) % numVerts;
		const float* vertA = &verts[vertIndexA * 3];
		const float* vertB = &verts[vertIndexB * 3];
		const float* vertC = &verts[vertIndexC * 3];

        // From A to B on the x/z plane
		float prevSegmentDir[3];
		btsGroundBuildVsub(prevSegmentDir, vertB, vertA);
		prevSegmentDir[1] = 0; // Squash onto x/z plane
		btsGroundBuildVsafeNormalize(prevSegmentDir);
		
        // From B to C on the x/z plane
		float currSegmentDir[3];
		btsGroundBuildVsub(currSegmentDir, vertC, vertB);
		currSegmentDir[1] = 0; // Squash onto x/z plane
		btsGroundBuildVsafeNormalize(currSegmentDir);

        // The y component of the cross product of the two normalized segment directions.
        // The X and Z components of the cross product are both zero because the two
        // segment direction vectors fall within the x/z plane.
        float cross = currSegmentDir[0] * prevSegmentDir[2] - prevSegmentDir[0] * currSegmentDir[2];

        // CCW perpendicular vector to AB.  The segment normal.
		const float prevSegmentNormX = -prevSegmentDir[2];
		const float prevSegmentNormZ = prevSegmentDir[0];

        // CCW perpendicular vector to BC.  The segment normal.
		const float currSegmentNormX = -currSegmentDir[2];
		const float currSegmentNormZ = currSegmentDir[0];

        // Average the two segment normals to get the proportional miter offset for B.
        // This isn't normalized because it's defining the distance and direction the corner will need to be
        // adjusted proportionally to the edge offsets to properly miter the adjoining edges.
		float cornerMiterX = (prevSegmentNormX + currSegmentNormX) * 0.5f;
		float cornerMiterZ = (prevSegmentNormZ + currSegmentNormZ) * 0.5f;
        const float cornerMiterSqMag = btsGroundBuildSqr(cornerMiterX) + btsGroundBuildSqr(cornerMiterZ);

        // If the magnitude of the segment normal average is less than about .69444,
        // the corner is an acute enough angle that the result should be beveled.
        const bool bevel = cornerMiterSqMag * MITER_LIMIT * MITER_LIMIT < 1.0f;

        // Scale the corner miter so it's proportional to how much the corner should be offset compared to the edges.
		if (cornerMiterSqMag > EPSILON)
		{
			const float scale = 1.0f / cornerMiterSqMag;
            cornerMiterX *= scale;
            cornerMiterZ *= scale;
		}

		if (bevel && cross < 0.0f) // If the corner is convex and an acute enough angle, generate a bevel.
		{
			if (numOutVerts + 2 > maxOutVerts)
			{
				return 0;
			}

            // Generate two bevel vertices at a distances from B proportional to the angle between the two segments.
            // Move each bevel vertex out proportional to the given offset.
			float d = (1.0f - (prevSegmentDir[0] * currSegmentDir[0] + prevSegmentDir[2] * currSegmentDir[2])) * 0.5f;

			outVerts[numOutVerts * 3 + 0] = vertB[0] + (-prevSegmentNormX + prevSegmentDir[0] * d) * offset;
			outVerts[numOutVerts * 3 + 1] = vertB[1];
			outVerts[numOutVerts * 3 + 2] = vertB[2] + (-prevSegmentNormZ + prevSegmentDir[2] * d) * offset;
			numOutVerts++;

			outVerts[numOutVerts * 3 + 0] = vertB[0] + (-currSegmentNormX - currSegmentDir[0] * d) * offset;
			outVerts[numOutVerts * 3 + 1] = vertB[1];
			outVerts[numOutVerts * 3 + 2] = vertB[2] + (-currSegmentNormZ - currSegmentDir[2] * d) * offset;
			numOutVerts++;
		}
		else
		{
			if (numOutVerts + 1 > maxOutVerts)
			{
				return 0;
			}

            // Move B along the miter direction by the specified offset.
			outVerts[numOutVerts * 3 + 0] = vertB[0] - cornerMiterX * offset;
			outVerts[numOutVerts * 3 + 1] = vertB[1];
			outVerts[numOutVerts * 3 + 2] = vertB[2] - cornerMiterZ * offset;
			numOutVerts++;
		}
	}

	return numOutVerts;
}

void btsGroundBuildMarkCylinderArea(btsGroundBuildContext* context, const float* position, const float radius, const float height,
                        unsigned char areaId, btsGroundBuildCompactHeightfield& compactHeightfield)
{
	btsGroundBuildAssert(context);

	btsGroundBuildScopedTimer timer(context, BTS_GROUND_BUILD_TIMER_MARK_CYLINDER_AREA);

	const int xSize = compactHeightfield.width;
	const int zSize = compactHeightfield.height;
	const int zStride = xSize; // For readability

	// Compute the bounding box of the cylinder
	const float cylinderBBMin[] =
	{
		position[0] - radius,
		position[1],
		position[2] - radius
	};
	const float cylinderBBMax[] =
	{
		position[0] + radius,
		position[1] + height,
		position[2] + radius
	};

	// Compute the grid footprint of the cylinder
	int minx = static_cast<int>((cylinderBBMin[0] - compactHeightfield.bmin[0]) / compactHeightfield.cs);
	int miny = static_cast<int>((cylinderBBMin[1] - compactHeightfield.bmin[1]) / compactHeightfield.ch);
	int minz = static_cast<int>((cylinderBBMin[2] - compactHeightfield.bmin[2]) / compactHeightfield.cs);
	int maxx = static_cast<int>((cylinderBBMax[0] - compactHeightfield.bmin[0]) / compactHeightfield.cs);
	int maxy = static_cast<int>((cylinderBBMax[1] - compactHeightfield.bmin[1]) / compactHeightfield.ch);
	int maxz = static_cast<int>((cylinderBBMax[2] - compactHeightfield.bmin[2]) / compactHeightfield.cs);

	// Early-out if the cylinder is completely outside the grid bounds.
    if (maxx < 0) { return; }
    if (minx >= xSize) { return; }
    if (maxz < 0) { return; }
    if (minz >= zSize) { return; }

	// Clamp the cylinder bounds to the grid.
    if (minx < 0) { minx = 0; }
    if (maxx >= xSize) { maxx = xSize - 1; }
    if (minz < 0) { minz = 0; }
    if (maxz >= zSize) { maxz = zSize - 1; }

	const float radiusSq = radius * radius;

	for (int z = minz; z <= maxz; ++z)
	{
		for (int x = minx; x <= maxx; ++x)
		{
			const btsGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
			const int maxSpanIndex = (cell.index + cell.count);

			const float cellX = compactHeightfield.bmin[0] + (static_cast<float>(x) + 0.5f) * compactHeightfield.cs;
			const float cellZ = compactHeightfield.bmin[2] + (static_cast<float>(z) + 0.5f) * compactHeightfield.cs;
			const float deltaX = cellX - position[0];
            const float deltaZ = cellZ - position[2];

			// Skip this column if it's too far from the center point of the cylinder.
            if (btsGroundBuildSqr(deltaX) + btsGroundBuildSqr(deltaZ) >= radiusSq)
            {
	            continue;
            }

			// Mark all overlapping spans
			for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex; ++spanIndex)
			{
				btsGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

				// Skip if span is removed.
				if (compactHeightfield.areas[spanIndex] == BTS_GROUND_BUILD_NULL_AREA)
				{
					continue;
				}

				// Mark if y extents overlap.
				if (static_cast<int>(span.y) >= miny && static_cast<int>(span.y) <= maxy)
				{
					compactHeightfield.areas[spanIndex] = areaId;
				}
			}
		}
	}
}
