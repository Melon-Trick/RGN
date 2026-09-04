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
#include <cfloat>

#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_common.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

/// @par
///
/// This method is meant to be used for quick, short distance checks.
///
/// If the path array is too small to hold the result, it will be filled as
/// far as possible from the start postion toward the end position.
///
/// <b>Using the Hit Parameter (t)</b>
///
/// If the hit parameter is a very high value (FLT_MAX), then the ray has hit
/// the end position. In this case the path represents a valid corridor to the
/// end position and the value of @p hitNormal is undefined.
///
/// If the hit parameter is zero, then the start position is on the wall that
/// was hit and the value of @p hitNormal is undefined.
///
/// If 0 < t < 1.0 then the following applies:
///
/// @code
/// distanceToHitBorder = distanceToEndPosition * t
/// hitPoint = startPos + (endPos - startPos) * t
/// @endcode
///
/// <b>Use Case Restriction</b>
///
/// The raycast ignores the y-value of the end position. (2D check.) This
/// places significant limits on how it can be used. For example:
///
/// Consider a scene where there is a main floor with a second floor balcony
/// that hangs over the main floor. So the first floor mesh extends below the
/// balcony mesh. The start position is somewhere on the first floor. The end
/// position is on the balcony.
///
/// The raycast will search toward the end position along the first floor mesh.
/// If it reaches the end position's xz-coordinates it will indicate FLT_MAX
/// (no wall hit), meaning it reached the end position. This is one example of why
/// this method is meant for short distance checks.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::raycast(btsGroundQueryPolyRef startRef, const float* startPos, const float* endPos,
								 const btsGroundQueryQueryFilter* filter,
								 float* t, float* hitNormal, btsGroundQueryPolyRef* path, int* pathCount, const int maxPath) const
{
	if (!t)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	btsGroundQueryRaycastHit hit{};
	hit.hitEdgeIndex = -1;
	hit.path = path;
	hit.maxPath = maxPath;

	btsGroundQueryStatus status = raycast(startRef, startPos, endPos, filter, 0, &hit);

	*t = hit.t;
	if (hitNormal)
		btsGroundQueryVcopy(hitNormal, hit.hitNormal);
	if (pathCount)
		*pathCount = hit.pathCount;

	return status;
}


/// @par
///
/// This method is meant to be used for quick, short distance checks.
///
/// If the path array is too small to hold the result, it will be filled as
/// far as possible from the start postion toward the end position.
///
/// <b>Using the Hit Parameter t of RaycastHit</b>
///
/// If the hit parameter is a very high value (FLT_MAX), then the ray has hit
/// the end position. In this case the path represents a valid corridor to the
/// end position and the value of @p hitNormal is undefined.
///
/// If the hit parameter is zero, then the start position is on the wall that
/// was hit and the value of @p hitNormal is undefined.
///
/// If 0 < t < 1.0 then the following applies:
///
/// @code
/// distanceToHitBorder = distanceToEndPosition * t
/// hitPoint = startPos + (endPos - startPos) * t
/// @endcode
///
/// <b>Use Case Restriction</b>
///
/// The raycast ignores the y-value of the end position. (2D check.) This
/// places significant limits on how it can be used. For example:
///
/// Consider a scene where there is a main floor with a second floor balcony
/// that hangs over the main floor. So the first floor mesh extends below the
/// balcony mesh. The start position is somewhere on the first floor. The end
/// position is on the balcony.
///
/// The raycast will search toward the end position along the first floor mesh.
/// If it reaches the end position's xz-coordinates it will indicate FLT_MAX
/// (no wall hit), meaning it reached the end position. This is one example of why
/// this method is meant for short distance checks.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::raycast(btsGroundQueryPolyRef startRef, const float* startPos, const float* endPos,
								 const btsGroundQueryQueryFilter* filter, const unsigned int options,
								 btsGroundQueryRaycastHit* hit, btsGroundQueryPolyRef prevRef) const
{
	btsGroundQueryAssert(m_nav);

	if (!hit)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	hit->t = 0.0F;
	hit->hitEdgeIndex = -1;
	btsGroundQueryVset(hit->hitNormal, 0.0F, 0.0F, 0.0F);
	hit->pathCount = 0;
	hit->pathCost = 0.0F;

	// Validate input
	if (!m_nav->isValidPolyRef(startRef) ||
		!startPos || !btsGroundQueryVisfinite(startPos) ||
		!endPos || !btsGroundQueryVisfinite(endPos) ||
		!filter ||
		hit->maxPath < 0 ||
		(hit->maxPath > 0 && !hit->path) ||
		(prevRef && !m_nav->isValidPolyRef(prevRef)))
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	float dir[3]{};
	float curPos[3]{};
	float lastPos[3]{};
	float verts[BTS_GROUND_QUERY_VERTS_PER_POLYGON * 3 + 3]{};
	int n = 0;

	btsGroundQueryVcopy(curPos, startPos);
	btsGroundQueryVsub(dir, endPos, startPos);
	btsGroundQueryStatus status = BTS_GROUND_QUERY_SUCCESS;

	const btsGroundQueryMeshTile* prevTile = nullptr;
	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryMeshTile* nextTile = nullptr;
	const btsGroundQueryPoly* prevPoly = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	const btsGroundQueryPoly* nextPoly = nullptr;
	btsGroundQueryPolyRef curRef = startRef;

	// The API input has been checked already, skip checking internal data.
	m_nav->getTileAndPolyByRefUnsafe(curRef, &tile, &poly);
	nextTile = prevTile = tile;
	nextPoly = prevPoly = poly;
	if (prevRef)
		m_nav->getTileAndPolyByRefUnsafe(prevRef, &prevTile, &prevPoly);

	while (curRef)
	{
		// Cast ray against current polygon.
		if (poly->vertCount == 0 || poly->vertCount > BTS_GROUND_QUERY_VERTS_PER_POLYGON)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

		// Collect vertices.
		int nv = 0;
		for (int i = 0; i < static_cast<int>(poly->vertCount); ++i)
		{
			btsGroundQueryVcopy(btsGroundQueryTupleAt(verts, nv, 3), btsGroundQueryTupleAt(tile->verts, poly->verts[i], 3));
			nv++;
		}

		float tmin = 0.0F;
		float tmax = 0.0F;
		int segMin = 0;
		int segMax = 0;
		if (!btsGroundQueryIntersectSegmentPoly2D(startPos, endPos, verts, nv, tmin, tmax, segMin, segMax))
		{
			// Could not hit the polygon, keep the old t and report hit.
			hit->pathCount = n;
			return status;
		}
		if (segMax < -1 || segMax >= nv)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

		hit->hitEdgeIndex = segMax;

		// Keep track of furthest t so far.
		if (tmax > hit->t)
			hit->t = tmax;

		// Store visited polygons.
		if (n < hit->maxPath)
			hit->path[n++] = curRef;
		else
			status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;

		// Ray end is completely inside the polygon.
		if (segMax == -1)
		{
			hit->t = FLT_MAX;
			hit->pathCount = n;

			// add the cost
			if (options & BTS_GROUND_QUERY_RAYCAST_USE_COSTS)
				hit->pathCost += filter->getCost(curPos, endPos, prevRef, prevTile, prevPoly, curRef, tile, poly, curRef, tile, poly);
			return status;
		}

		// Follow neighbours.
		btsGroundQueryPolyRef nextRef = 0;

		for (unsigned int i = poly->firstLink; i != BTS_GROUND_QUERY_NULL_LINK; i = tile->links[i].next)
		{
			const btsGroundQueryLink* link = &tile->links[i];

			// Find link which contains this edge.
			if (static_cast<int>(link->edge) != segMax)
				continue;

			// Get pointer to the next polygon.
			nextTile = nullptr;
			nextPoly = nullptr;
			m_nav->getTileAndPolyByRefUnsafe(link->ref, &nextTile, &nextPoly);

			// Skip off-mesh connections.
			if (nextPoly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
				continue;

			// Skip links based on filter.
			if (!filter->passFilter(link->ref, nextTile, nextPoly))
				continue;

			// If the link is internal, just return the ref.
			if (link->side == 0xff)
			{
				nextRef = link->ref;
				break;
			}

			// If the link is at tile boundary,

			// Check if the link spans the whole edge, and accept.
			if (link->bmin == 0 && link->bmax == 255)
			{
				nextRef = link->ref;
				break;
			}

			// Check for partial edge links.
			const int v0 = poly->verts[link->edge];
			const int v1 = poly->verts[(link->edge+1) % poly->vertCount];
			const float* left = btsGroundQueryTupleAt(tile->verts, v0, 3);
			const float* right = btsGroundQueryTupleAt(tile->verts, v1, 3);

			// Check that the intersection lies inside the link portal.
			if (link->side == 0 || link->side == 4)
			{
				// Calculate link size.
				const float s = 1.0f/255.0f;
				float lmin = left[2] + (right[2] - left[2]) * (static_cast<float>(link->bmin) * s);
				float lmax = left[2] + (right[2] - left[2]) * (static_cast<float>(link->bmax) * s);
				if (lmin > lmax) btsGroundQuerySwap(lmin, lmax);

				// Find Z intersection.
				const float z = startPos[2] + (endPos[2] - startPos[2]) * tmax;
				if (z >= lmin && z <= lmax)
				{
					nextRef = link->ref;
					break;
				}
			}
			else if (link->side == 2 || link->side == 6)
			{
				// Calculate link size.
				const float s = 1.0f/255.0f;
				float lmin = left[0] + (right[0] - left[0]) * (static_cast<float>(link->bmin) * s);
				float lmax = left[0] + (right[0] - left[0]) * (static_cast<float>(link->bmax) * s);
				if (lmin > lmax) btsGroundQuerySwap(lmin, lmax);

				// Find X intersection.
				const float x = startPos[0] + (endPos[0] - startPos[0]) * tmax;
				if (x >= lmin && x <= lmax)
				{
					nextRef = link->ref;
					break;
				}
			}
		}

		// add the cost
		if (options & BTS_GROUND_QUERY_RAYCAST_USE_COSTS)
		{
			// compute the intersection point at the furthest end of the polygon
			// and correct the height (since the raycast moves in 2d)
			btsGroundQueryVcopy(lastPos, curPos);
			btsGroundQueryVmad(curPos, startPos, dir, hit->t);
			float* e1 = btsGroundQueryTupleAt(verts, segMax, 3);
			float* e2 = btsGroundQueryTupleAt(verts, (segMax + 1) % nv, 3);
			float eDir[3]{};
			float diff[3]{};
			btsGroundQueryVsub(eDir, e2, e1);
			btsGroundQueryVsub(diff, curPos, e1);
			const float denominator = btsGroundQueryAbs(eDir[0]) > btsGroundQueryAbs(eDir[2]) ? eDir[0] : eDir[2];
			const float numerator = btsGroundQueryAbs(eDir[0]) > btsGroundQueryAbs(eDir[2]) ? diff[0] : diff[2];
			const float s = denominator != 0.0F ? numerator / denominator : 0.0F;
			curPos[1] = e1[1] + eDir[1] * s;

			hit->pathCost += filter->getCost(lastPos, curPos, prevRef, prevTile, prevPoly, curRef, tile, poly, nextRef, nextTile, nextPoly);
		}

		if (!nextRef)
		{
			// No neighbour, we hit a wall.

			// Calculate hit normal.
			const int a = segMax;
			const int b = segMax+1 < nv ? segMax+1 : 0;
			const float* va = btsGroundQueryTupleAt(verts, a, 3);
			const float* vb = btsGroundQueryTupleAt(verts, b, 3);
			const float dx = vb[0] - va[0];
			const float dz = vb[2] - va[2];
			hit->hitNormal[0] = dz;
			hit->hitNormal[1] = 0;
			hit->hitNormal[2] = -dx;
			btsGroundQueryVnormalize(hit->hitNormal);

			hit->pathCount = n;
			return status;
		}

		// No hit, advance to neighbour polygon.
		prevRef = curRef;
		curRef = nextRef;
		prevTile = tile;
		tile = nextTile;
		prevPoly = poly;
		poly = nextPoly;

		if (status & BTS_GROUND_QUERY_BUFFER_TOO_SMALL)
		{
			status |= BTS_GROUND_QUERY_PARTIAL_RESULT;
			break;
		}
	}

	hit->pathCount = n;

	return status;
}

/// @par
///
/// At least one result array must be provided.
///
/// The order of the result set is from least to highest cost to reach the polygon.
///
/// A common use case for this method is to perform Dijkstra searches.
/// Candidate polygons are found by searching the graph beginning at the start polygon.
///
/// If a polygon is not found via the graph search, even if it intersects the
/// search circle, it will not be included in the result set. For example:
///
/// polyA is the start polygon.
/// polyB shares an edge with polyA. (Is adjacent.)
/// polyC shares an edge with polyB, but not with polyA
/// Even if the search circle overlaps polyC, it will not be included in the
/// result set unless polyB is also in the set.
///
/// The value of the center point is used as the start position for cost
/// calculations. It is not projected onto the surface of the mesh, so its
/// y-value will effect the costs.
///
/// Intersection tests occur in 2D. All polygons and the search circle are
/// projected onto the xz-plane. So the y-value of the center point does not
/// effect intersection tests.
///
/// If the result arrays are to small to hold the entire result set, they will be
/// filled to capacity.
///
