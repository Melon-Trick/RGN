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
#include <cstring>
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

namespace
{
constexpr int maximumNeighbourhoodStackSize = 48;
constexpr int maximumPortalIntervalCount = 16;
constexpr int positionComponentCount = 3;
constexpr int segmentComponentCount = 6;

struct btsGroundQuerySegInterval
{
	btsGroundQueryPolyRef ref;
	short tmin;
	short tmax;
};

void insertInterval(btsGroundQuerySegInterval* intervals, int& intervalCount,
					const int maximumIntervalCount, const short minimum,
					const short maximum, const btsGroundQueryPolyRef ref)
{
	if (intervalCount + 1 > maximumIntervalCount)
		return;

	int insertionIndex = 0;
	while (insertionIndex < intervalCount && maximum > intervals[insertionIndex].tmin)
		++insertionIndex;

	if (intervalCount - insertionIndex > 0)
	{
		std::memmove(intervals + insertionIndex + 1, intervals + insertionIndex,
					sizeof(btsGroundQuerySegInterval)
						* static_cast<size_t>(intervalCount - insertionIndex));
	}
	intervals[insertionIndex] = {ref, minimum, maximum};
	++intervalCount;
}
} // namespace

btsGroundQueryStatus btsGroundQueryNavMeshQuery::findLocalNeighbourhood(btsGroundQueryPolyRef startRef, const float* centerPos, const float radius,
												const btsGroundQueryQueryFilter* filter,
												btsGroundQueryPolyRef* resultRef, btsGroundQueryPolyRef* resultParent,
												int* resultCount, const int maxResult) const
{
	btsGroundQueryAssert(m_nav);
	btsGroundQueryAssert(m_tinyNodePool);

	if (!resultCount)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	*resultCount = 0;

	if (!m_nav->isValidPolyRef(startRef) ||
		!centerPos || !btsGroundQueryVisfinite(centerPos) ||
		radius < 0 || !btsGroundQueryMathIsfinite(radius) ||
		!filter || maxResult < 0 || (maxResult > 0 && !resultRef))
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	btsGroundQueryNode* stack[maximumNeighbourhoodStackSize]{};
	int nstack = 0;

	m_tinyNodePool->clear();

	btsGroundQueryNode* startNode = m_tinyNodePool->getNode(startRef);
	if (!startNode)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_NODES;

	startNode->setParentIndex(0);
	startNode->id = startRef;
	startNode->setFlags(BTS_GROUND_QUERY_NODE_CLOSED);
	stack[nstack++] = startNode;

	const float radiusSqr = btsGroundQuerySqr(radius);

	float pa[BTS_GROUND_QUERY_VERTS_PER_POLYGON * positionComponentCount]{};
	float pb[BTS_GROUND_QUERY_VERTS_PER_POLYGON * positionComponentCount]{};

	btsGroundQueryStatus status = BTS_GROUND_QUERY_SUCCESS;

	int n = 0;
	if (n < maxResult)
	{
		resultRef[n] = startNode->id;
		if (resultParent)
			resultParent[n] = 0;
		++n;
	}
	else
	{
		status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
	}

	while (nstack)
	{
		// Pop front.
		btsGroundQueryNode* curNode = stack[0];
		for (int i = 0; i < nstack-1; ++i)
			stack[i] = stack[i+1];
		nstack--;

		// Get poly and tile.
		// The API input has been checked already, skip checking internal data.
		const btsGroundQueryPolyRef curRef = curNode->id;
		const btsGroundQueryMeshTile* curTile = nullptr;
		const btsGroundQueryPoly* curPoly = nullptr;
		m_nav->getTileAndPolyByRefUnsafe(curRef, &curTile, &curPoly);

		for (unsigned int i = curPoly->firstLink; i != BTS_GROUND_QUERY_NULL_LINK; i = curTile->links[i].next)
		{
			const btsGroundQueryLink* link = &curTile->links[i];
			btsGroundQueryPolyRef neighbourRef = link->ref;
			// Skip invalid neighbours.
			if (!neighbourRef)
				continue;

			// Skip if cannot alloca more nodes.
			btsGroundQueryNode* neighbourNode = m_tinyNodePool->getNode(neighbourRef);
			if (!neighbourNode)
				continue;
			// Skip visited.
			if (neighbourNode->flags & BTS_GROUND_QUERY_NODE_CLOSED)
				continue;

			// Expand to neighbour
			const btsGroundQueryMeshTile* neighbourTile = nullptr;
			const btsGroundQueryPoly* neighbourPoly = nullptr;
			m_nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);

			// Skip off-mesh connections.
			if (neighbourPoly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
				continue;

			// Do not advance if the polygon is excluded by the filter.
			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;

			// Find edge and calc distance to the edge.
			float va[positionComponentCount]{};
			float vb[positionComponentCount]{};
			if (!getPortalPoints(curRef, curPoly, curTile, neighbourRef, neighbourPoly, neighbourTile, va, vb))
				continue;

			// If the circle is not touching the next polygon, skip it.
			float tseg = 0.0F;
			float distSqr = btsGroundQueryDistancePtSegSqr2D(centerPos, va, vb, tseg);
			if (distSqr > radiusSqr)
				continue;

			// Mark node visited, this is done before the overlap test so that
			// we will not visit the poly again if the test fails.
			neighbourNode->addFlags(BTS_GROUND_QUERY_NODE_CLOSED);
			neighbourNode->setParentIndex(m_tinyNodePool->getNodeIdx(curNode));

			// Check that the polygon does not collide with existing polygons.

			// Collect vertices of the neighbour poly.
			const int npa = neighbourPoly->vertCount;
			for (int k = 0; k < npa; ++k)
				btsGroundQueryVcopy(
					btsGroundQueryTupleAt(pa, k, positionComponentCount),
					btsGroundQueryTupleAt(
						neighbourTile->verts, neighbourPoly->verts[k], positionComponentCount));

			bool overlap = false;
			for (int j = 0; j < n; ++j)
			{
				btsGroundQueryPolyRef pastRef = resultRef[j];

				// Connected polys do not overlap.
				bool connected = false;
				for (unsigned int k = curPoly->firstLink; k != BTS_GROUND_QUERY_NULL_LINK; k = curTile->links[k].next)
				{
					if (curTile->links[k].ref == pastRef)
					{
						connected = true;
						break;
					}
				}
				if (connected)
					continue;

				// Potentially overlapping.
				const btsGroundQueryMeshTile* pastTile = nullptr;
				const btsGroundQueryPoly* pastPoly = nullptr;
				m_nav->getTileAndPolyByRefUnsafe(pastRef, &pastTile, &pastPoly);

				// Get vertices and test overlap
				const int npb = pastPoly->vertCount;
				for (int k = 0; k < npb; ++k)
					btsGroundQueryVcopy(
						btsGroundQueryTupleAt(pb, k, positionComponentCount),
						btsGroundQueryTupleAt(
							pastTile->verts, pastPoly->verts[k], positionComponentCount));

				if (btsGroundQueryOverlapPolyPoly2D(pa,npa, pb,npb))
				{
					overlap = true;
					break;
				}
			}
			if (overlap)
				continue;

			// This poly is fine, store and advance to the poly.
			if (n < maxResult)
			{
				resultRef[n] = neighbourRef;
				if (resultParent)
					resultParent[n] = curRef;
				++n;
			}
			else
			{
				status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
			}

			if (nstack < maximumNeighbourhoodStackSize)
			{
				stack[nstack++] = neighbourNode;
			}
		}
	}

	*resultCount = n;

	return status;
}


/// @par
///
/// If the @p segmentRefs parameter is provided, then all polygon segments will be returned.
/// Otherwise only the wall segments are returned.
///
/// A segment that is normally a portal will be included in the result set as a
/// wall if the @p filter results in the neighbor polygon becoomming impassable.
///
/// The @p segmentVerts and @p segmentRefs buffers should normally be sized for the
/// maximum segments per polygon of the source navigation mesh.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::getPolyWallSegments(btsGroundQueryPolyRef ref, const btsGroundQueryQueryFilter* filter,
											 float* segmentVerts, btsGroundQueryPolyRef* segmentRefs, int* segmentCount,
											 const int maxSegments) const
{
	btsGroundQueryAssert(m_nav);

	if (!segmentCount)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	*segmentCount = 0;

	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	if (btsGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(ref, &tile, &poly)))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	if (!filter || !segmentVerts || maxSegments < 0)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	int n = 0;
	btsGroundQuerySegInterval intervals[maximumPortalIntervalCount]{};
	int intervalCount = 0;

	const bool storePortals = segmentRefs != nullptr;

	btsGroundQueryStatus status = BTS_GROUND_QUERY_SUCCESS;

	for (int i = 0, j = static_cast<int>(poly->vertCount)-1; i < static_cast<int>(poly->vertCount); j = i++)
	{
		// Skip non-solid edges.
		intervalCount = 0;
		if (poly->neis[j] & BTS_GROUND_QUERY_EXT_LINK)
		{
			// Tile border.
			for (unsigned int k = poly->firstLink; k != BTS_GROUND_QUERY_NULL_LINK; k = tile->links[k].next)
			{
				const btsGroundQueryLink* link = &tile->links[k];
				if (link->edge == j)
				{
					if (link->ref != 0)
					{
						const btsGroundQueryMeshTile* neiTile = nullptr;
						const btsGroundQueryPoly* neiPoly = nullptr;
						m_nav->getTileAndPolyByRefUnsafe(link->ref, &neiTile, &neiPoly);
						if (filter->passFilter(link->ref, neiTile, neiPoly))
						{
							insertInterval(intervals, intervalCount, maximumPortalIntervalCount,
								static_cast<short>(link->bmin), static_cast<short>(link->bmax), link->ref);
						}
					}
				}
			}
		}
		else
		{
			// Internal edge
			btsGroundQueryPolyRef neiRef = 0;
			if (poly->neis[j])
			{
				const unsigned int idx = static_cast<unsigned int>(poly->neis[j]-1);
				neiRef = m_nav->getPolyRefBase(tile) | idx;
				if (!filter->passFilter(neiRef, tile, &tile->polys[idx]))
					neiRef = 0;
			}

			// If the edge leads to another polygon and portals are not stored, skip.
			if (neiRef != 0 && !storePortals)
				continue;

			if (n < maxSegments)
			{
				const float* vj = btsGroundQueryTupleAt(tile->verts, poly->verts[j], positionComponentCount);
				const float* vi = btsGroundQueryTupleAt(tile->verts, poly->verts[i], positionComponentCount);
				float* seg = btsGroundQueryTupleAt(segmentVerts, n, segmentComponentCount);
				btsGroundQueryVcopy(seg+0, vj);
				btsGroundQueryVcopy(seg+3, vi);
				if (segmentRefs)
					segmentRefs[n] = neiRef;
				n++;
			}
			else
			{
				status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
			}

			continue;
		}

		// Add sentinels
		insertInterval(intervals, intervalCount, maximumPortalIntervalCount, -1, 0, 0);
		insertInterval(intervals, intervalCount, maximumPortalIntervalCount, 255, 256, 0);

		// Store segments.
		const float* vj = btsGroundQueryTupleAt(tile->verts, poly->verts[j], positionComponentCount);
		const float* vi = btsGroundQueryTupleAt(tile->verts, poly->verts[i], positionComponentCount);
		for (int k = 1; k < intervalCount; ++k)
		{
			// Portal segment.
			if (storePortals && intervals[k].ref)
			{
				const float tmin = static_cast<float>(intervals[k].tmin) / 255.0F;
				const float tmax = static_cast<float>(intervals[k].tmax) / 255.0F;
				if (n < maxSegments)
				{
					float* seg = btsGroundQueryTupleAt(segmentVerts, n, segmentComponentCount);
					btsGroundQueryVlerp(seg+0, vj,vi, tmin);
					btsGroundQueryVlerp(seg+3, vj,vi, tmax);
					if (segmentRefs)
						segmentRefs[n] = intervals[k].ref;
					n++;
				}
				else
				{
					status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
				}
			}

			// Wall segment.
			const int imin = intervals[k - 1].tmax;
			const int imax = intervals[k].tmin;
			if (imin != imax)
			{
				const float tmin = static_cast<float>(imin)/255.0f;
				const float tmax = static_cast<float>(imax)/255.0f;
				if (n < maxSegments)
				{
					float* seg = btsGroundQueryTupleAt(segmentVerts, n, segmentComponentCount);
					btsGroundQueryVlerp(seg+0, vj,vi, tmin);
					btsGroundQueryVlerp(seg+3, vj,vi, tmax);
					if (segmentRefs)
						segmentRefs[n] = 0;
					n++;
				}
				else
				{
					status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
				}
			}
		}
	}

	*segmentCount = n;

	return status;
}

/// @par
///
/// @p hitPos is not adjusted using the height detail data.
///
/// @p hitDist will equal the search radius if there is no wall within the
/// radius. In this case the values of @p hitPos and @p hitNormal are
/// undefined.
///
/// The normal will become unpredicable if @p hitDist is a very small number.
///
