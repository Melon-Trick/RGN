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
#include <float.h>
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_node_relaxation.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

btsGroundQueryStatus btsGroundQueryNavMeshQuery::findRandomPoint(const btsGroundQueryQueryFilter* filter, float (*frand)(),
										 btsGroundQueryPolyRef* randomRef, float* randomPt) const
{
	btsGroundQueryAssert(m_nav);

	if (!filter || !frand || !randomRef || !randomPt)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// Randomly pick one tile. Assume that all tiles cover roughly the same area.
	const btsGroundQueryMeshTile* tile = nullptr;
	float tsum = 0.0f;
	for (int i = 0; i < m_nav->getMaxTiles(); i++)
	{
		const btsGroundQueryMeshTile* t = m_nav->getTile(i);
		if (!t || !t->header) continue;

		// Choose random tile using reservoir sampling.
		const float area = 1.0f; // Could be tile area too.
		tsum += area;
		const float u = frand();
		if (u*tsum <= area)
			tile = t;
	}
	if (!tile)
		return BTS_GROUND_QUERY_FAILURE;

	// Randomly pick one polygon weighted by polygon area.
	const btsGroundQueryPoly* poly = nullptr;
	btsGroundQueryPolyRef polyRef = 0;
	const btsGroundQueryPolyRef base = m_nav->getPolyRefBase(tile);

	float areaSum = 0.0f;
	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		const btsGroundQueryPoly* p = &tile->polys[i];
		// Do not return off-mesh connection polygons.
		if (p->getType() != BTS_GROUND_QUERY_POLYTYPE_GROUND)
			continue;
		// Must pass filter
		const btsGroundQueryPolyRef ref = base | static_cast<btsGroundQueryPolyRef>(i);
		if (!filter->passFilter(ref, tile, p))
			continue;

		// Calc area of the polygon.
		float polyArea = 0.0f;
		for (int j = 2; j < p->vertCount; ++j)
		{
			const float* va = btsGroundQueryTupleAt(tile->verts, p->verts[0], 3);
			const float* vb = btsGroundQueryTupleAt(tile->verts, p->verts[j-1], 3);
			const float* vc = btsGroundQueryTupleAt(tile->verts, p->verts[j], 3);
			polyArea += btsGroundQueryTriArea2D(va,vb,vc);
		}

		// Choose random polygon weighted by area, using reservoir sampling.
		areaSum += polyArea;
		const float u = frand();
		if (u*areaSum <= polyArea)
		{
			poly = p;
			polyRef = ref;
		}
	}

	if (!poly)
		return BTS_GROUND_QUERY_FAILURE;

	// Randomly pick point on polygon.
	const float* v = btsGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
	float verts[3*BTS_GROUND_QUERY_VERTS_PER_POLYGON]{};
	float areas[BTS_GROUND_QUERY_VERTS_PER_POLYGON]{};
	btsGroundQueryVcopy(verts,v);
	for (int j = 1; j < poly->vertCount; ++j)
	{
		v = btsGroundQueryTupleAt(tile->verts, poly->verts[j], 3);
		btsGroundQueryVcopy(btsGroundQueryTupleAt(verts, j, 3),v);
	}

	const float s = frand();
	const float t = frand();

	float pt[3]{};
	btsGroundQueryRandomPointInConvexPoly(verts, poly->vertCount, areas, s, t, pt);

	const btsGroundQueryStatus projectionStatus = closestPointOnPoly(polyRef, pt, pt, nullptr);
	if (btsGroundQueryStatusFailed(projectionStatus))
		return projectionStatus;

	btsGroundQueryVcopy(randomPt, pt);
	*randomRef = polyRef;

	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMeshQuery::findRandomPointAroundCircle(btsGroundQueryPolyRef startRef, const float* centerPos, const float maxRadius,
													 const btsGroundQueryQueryFilter* filter, float (*frand)(),
													 btsGroundQueryPolyRef* randomRef, float* randomPt) const
{
	btsGroundQueryAssert(m_nav);
	btsGroundQueryAssert(m_nodePool);
	btsGroundQueryAssert(m_openList);

	// Validate input
	if (!m_nav->isValidPolyRef(startRef) ||
		!centerPos || !btsGroundQueryVisfinite(centerPos) ||
		maxRadius < 0 || !btsGroundQueryMathIsfinite(maxRadius) ||
		!filter || !frand || !randomRef || !randomPt)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	const btsGroundQueryMeshTile* startTile = nullptr;
	const btsGroundQueryPoly* startPoly = nullptr;
	m_nav->getTileAndPolyByRefUnsafe(startRef, &startTile, &startPoly);
	if (!filter->passFilter(startRef, startTile, startPoly))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	m_nodePool->clear();
	m_openList->clear();

	btsGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	if (!startNode)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_NODES;
	btsGroundQueryVcopy(startNode->pos, centerPos);
	startNode->setParentIndex(0);
	startNode->cost = 0.0f;
	startNode->total = 0.0f;
	startNode->id = startRef;
	startNode->setFlags(BTS_GROUND_QUERY_NODE_OPEN);
	m_openList->push(startNode);

	btsGroundQueryStatus status = BTS_GROUND_QUERY_SUCCESS;

	const float radiusSqr = btsGroundQuerySqr(maxRadius);
	float areaSum = 0.0f;

	const btsGroundQueryMeshTile* randomTile = nullptr;
	const btsGroundQueryPoly* randomPoly = nullptr;
	btsGroundQueryPolyRef randomPolyRef = 0;

	while (!m_openList->empty())
	{
		btsGroundQueryNode* bestNode = m_openList->pop();
		bestNode->clearFlags(BTS_GROUND_QUERY_NODE_OPEN);
		bestNode->addFlags(BTS_GROUND_QUERY_NODE_CLOSED);

		// Get poly and tile.
		// The API input has been checked already, skip checking internal data.
		const btsGroundQueryPolyRef bestRef = bestNode->id;
		const btsGroundQueryMeshTile* bestTile = nullptr;
		const btsGroundQueryPoly* bestPoly = nullptr;
		m_nav->getTileAndPolyByRefUnsafe(bestRef, &bestTile, &bestPoly);

		// Place random locations on on ground.
		if (bestPoly->getType() == BTS_GROUND_QUERY_POLYTYPE_GROUND)
		{
			// Calc area of the polygon.
			float polyArea = 0.0f;
			for (int j = 2; j < bestPoly->vertCount; ++j)
			{
				const float* va = btsGroundQueryTupleAt(bestTile->verts, bestPoly->verts[0], 3);
				const float* vb = btsGroundQueryTupleAt(bestTile->verts, bestPoly->verts[j-1], 3);
				const float* vc = btsGroundQueryTupleAt(bestTile->verts, bestPoly->verts[j], 3);
				polyArea += btsGroundQueryTriArea2D(va,vb,vc);
			}
			// Choose random polygon weighted by area, using reservoir sampling.
			areaSum += polyArea;
			const float u = frand();
			if (u*areaSum <= polyArea)
			{
				randomTile = bestTile;
				randomPoly = bestPoly;
				randomPolyRef = bestRef;
			}
		}


		// Get parent poly and tile.
		btsGroundQueryPolyRef parentRef = 0;
		if (bestNode->pidx)
			parentRef = m_nodePool->getNodeRefAtIdx(bestNode->pidx);

		for (unsigned int i = bestPoly->firstLink; i != BTS_GROUND_QUERY_NULL_LINK; i = bestTile->links[i].next)
		{
			const btsGroundQueryLink* link = &bestTile->links[i];
			btsGroundQueryPolyRef neighbourRef = link->ref;
			// Skip invalid neighbours and do not follow back to parent.
			if (!neighbourRef || neighbourRef == parentRef)
				continue;

			// Expand to neighbour
			const btsGroundQueryMeshTile* neighbourTile = nullptr;
			const btsGroundQueryPoly* neighbourPoly = nullptr;
			m_nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);

			// Do not advance if the polygon is excluded by the filter.
			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;

			// Find edge and calc distance to the edge.
			float va[3]{};
			float vb[3]{};
			if (!getPortalPoints(bestRef, bestPoly, bestTile, neighbourRef, neighbourPoly, neighbourTile, va, vb))
				continue;

			// If the circle is not touching the next polygon, skip it.
			float tseg = 0.0f;
			float distSqr = btsGroundQueryDistancePtSegSqr2D(centerPos, va, vb, tseg);
			if (distSqr > radiusSqr)
				continue;

			btsGroundQueryNode* neighbourNode = m_nodePool->getNode(neighbourRef);
			if (!neighbourNode)
			{
				status |= BTS_GROUND_QUERY_OUT_OF_NODES;
				continue;
			}

			if (neighbourNode->flags & BTS_GROUND_QUERY_NODE_CLOSED)
				continue;

			// Cost
			if (neighbourNode->flags == 0)
				btsGroundQueryVlerp(neighbourNode->pos, va, vb, 0.5f);

			const float total = bestNode->total + btsGroundQueryVdist(bestNode->pos, neighbourNode->pos);

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & BTS_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;

			btsGroundQueryRelaxNode(*m_nodePool, *m_openList, *neighbourNode,
									neighbourRef, *bestNode, total);
		}
	}

	if (!randomPoly)
		return BTS_GROUND_QUERY_FAILURE;

	// Randomly pick point on polygon.
	const float* v = btsGroundQueryTupleAt(randomTile->verts, randomPoly->verts[0], 3);
	float verts[3*BTS_GROUND_QUERY_VERTS_PER_POLYGON]{};
	float areas[BTS_GROUND_QUERY_VERTS_PER_POLYGON]{};
	btsGroundQueryVcopy(verts,v);
	for (int j = 1; j < randomPoly->vertCount; ++j)
	{
		v = btsGroundQueryTupleAt(randomTile->verts, randomPoly->verts[j], 3);
		btsGroundQueryVcopy(btsGroundQueryTupleAt(verts, j, 3),v);
	}

	const float s = frand();
	const float t = frand();

	float pt[3]{};
	btsGroundQueryRandomPointInConvexPoly(verts, randomPoly->vertCount, areas, s, t, pt);

	const btsGroundQueryStatus projectionStatus = closestPointOnPoly(randomPolyRef, pt, pt, nullptr);
	if (btsGroundQueryStatusFailed(projectionStatus))
		return projectionStatus;

	btsGroundQueryVcopy(randomPt, pt);
	*randomRef = randomPolyRef;

	return status;
}


//////////////////////////////////////////////////////////////////////////////////////////

/// @par
///
/// Uses the detail polygons to find the surface height. (Most accurate.)
///
/// @p pos does not have to be within the bounds of the polygon or navigation mesh.
///
/// See closestPointOnPolyBoundary() for a limited but faster option.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::closestPointOnPoly(btsGroundQueryPolyRef ref, const float* pos, float* closest, bool* posOverPoly) const
{
	btsGroundQueryAssert(m_nav);
	if (!m_nav->isValidPolyRef(ref) ||
		!pos || !btsGroundQueryVisfinite(pos) ||
		!closest)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	m_nav->closestPointOnPoly(ref, pos, closest, posOverPoly);
	return BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// Much faster than closestPointOnPoly().
///
/// If the provided position lies within the polygon's xz-bounds (above or below),
/// then @p pos and @p closest will be equal.
///
/// The height of @p closest will be the polygon boundary.  The height detail is not used.
///
/// @p pos does not have to be within the bounds of the polybon or the navigation mesh.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::closestPointOnPolyBoundary(btsGroundQueryPolyRef ref, const float* pos, float* closest) const
{
	btsGroundQueryAssert(m_nav);

	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	if (btsGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(ref, &tile, &poly)))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	if (!pos || !btsGroundQueryVisfinite(pos) || !closest)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// Collect vertices.
	float verts[BTS_GROUND_QUERY_VERTS_PER_POLYGON*3]{};
	float edged[BTS_GROUND_QUERY_VERTS_PER_POLYGON]{};
	float edget[BTS_GROUND_QUERY_VERTS_PER_POLYGON]{};
	int nv = 0;
	for (int i = 0; i < static_cast<int>(poly->vertCount); ++i)
	{
		btsGroundQueryVcopy(btsGroundQueryTupleAt(verts, nv, 3),
			btsGroundQueryTupleAt(tile->verts, poly->verts[i], 3));
		nv++;
	}

	bool inside = btsGroundQueryDistancePtPolyEdgesSqr(pos, verts, nv, edged, edget);
	if (inside)
	{
		// Point is inside the polygon, return the point.
		btsGroundQueryVcopy(closest, pos);
	}
	else
	{
		// Point is outside the polygon, btsGroundQueryClamp to nearest edge.
		float dmin = edged[0];
		int imin = 0;
		for (int i = 1; i < nv; ++i)
		{
			if (edged[i] < dmin)
			{
				dmin = edged[i];
				imin = i;
			}
		}
		const float* va = btsGroundQueryTupleAt(verts, imin, 3);
		const float* vb = btsGroundQueryTupleAt(verts, (imin+1)%nv, 3);
		btsGroundQueryVlerp(closest, va, vb, edget[imin]);
	}

	return BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// Will return #BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM if the provided position is outside the xz-bounds
/// of the polygon.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::getPolyHeight(btsGroundQueryPolyRef ref, const float* pos, float* height) const
{
	btsGroundQueryAssert(m_nav);

	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	if (btsGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(ref, &tile, &poly)))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	if (!pos || !btsGroundQueryVisfinite2D(pos))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// We used to return success for offmesh connections, but the
	// getPolyHeight in BTS Ground QueryNavMesh does not do this, so special
	// case it here.
	if (poly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
	{
		const float* v0 = btsGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
		const float* v1 = btsGroundQueryTupleAt(tile->verts, poly->verts[1], 3);
		float t = 0.0f;
		btsGroundQueryDistancePtSegSqr2D(pos, v0, v1, t);
		if (height)
			*height = v0[1] + (v1[1] - v0[1])*t;

		return BTS_GROUND_QUERY_SUCCESS;
	}

	return m_nav->getPolyHeight(tile, poly, pos, height)
		? BTS_GROUND_QUERY_SUCCESS
		: BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
}

namespace
{
class btsGroundQueryFindNearestPolyQuery final : public btsGroundQueryPolyQuery
{
	const btsGroundQueryNavMeshQuery* m_query;
	const float* m_center;
	float m_nearestDistanceSqr{FLT_MAX};
	btsGroundQueryPolyRef m_nearestRef{0};
	float m_nearestPoint[3]{};
	bool m_overPoly{false};

public:
	btsGroundQueryFindNearestPolyQuery(const btsGroundQueryNavMeshQuery* query, const float* center)
		: m_query(query), m_center(center)
	{
	}

	~btsGroundQueryFindNearestPolyQuery() override = default;
	btsGroundQueryFindNearestPolyQuery(const btsGroundQueryFindNearestPolyQuery&) = delete;
	btsGroundQueryFindNearestPolyQuery& operator=(const btsGroundQueryFindNearestPolyQuery&) = delete;
	btsGroundQueryFindNearestPolyQuery(btsGroundQueryFindNearestPolyQuery&&) = delete;
	btsGroundQueryFindNearestPolyQuery& operator=(btsGroundQueryFindNearestPolyQuery&&) = delete;

	btsGroundQueryPolyRef nearestRef() const { return m_nearestRef; }
	const float* nearestPoint() const { return m_nearestPoint; }
	bool isOverPoly() const { return m_overPoly; }

	void process(const btsGroundQueryMeshTile* tile, btsGroundQueryPoly** polys,
		btsGroundQueryPolyRef* refs, int count) override
	{
		btsGroundQueryIgnoreUnused(polys);

		for (int i = 0; i < count; ++i)
		{
			btsGroundQueryPolyRef ref = refs[i];
			float closestPtPoly[3]{};
			float diff[3]{};
			bool posOverPoly = false;
			float d = 0.0f;
			if (btsGroundQueryStatusFailed(
					m_query->closestPointOnPoly(ref, m_center, closestPtPoly, &posOverPoly)))
				continue;

			// If a point is directly over a polygon and closer than
			// climb height, favor that instead of straight line nearest point.
			btsGroundQueryVsub(diff, m_center, closestPtPoly);
			if (posOverPoly)
			{
				d = btsGroundQueryAbs(diff[1]) - tile->header->walkableClimb;
				d = d > 0 ? d*d : 0;
			}
			else
			{
				d = btsGroundQueryVlenSqr(diff);
			}

			if (d < m_nearestDistanceSqr)
			{
				btsGroundQueryVcopy(m_nearestPoint, closestPtPoly);

				m_nearestDistanceSqr = d;
				m_nearestRef = ref;
				m_overPoly = posOverPoly;
			}
		}
	}
};
}

/// @par
///
/// @note If the search box does not intersect any polygons the search will
/// return #BTS_GROUND_QUERY_SUCCESS, but @p nearestRef will be zero. So if in doubt, check
/// @p nearestRef before using @p nearestPt.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::findNearestPoly(const float* center, const float* halfExtents,
										 const btsGroundQueryQueryFilter* filter,
										 btsGroundQueryPolyRef* nearestRef, float* nearestPt) const
{
	return findNearestPoly(center, halfExtents, filter, nearestRef, nearestPt, nullptr);
}

// If center and nearestPt point to an equal position, isOverPoly will be true;
// however there's also a special case of climb height inside the polygon (see btsGroundQueryFindNearestPolyQuery)
btsGroundQueryStatus btsGroundQueryNavMeshQuery::findNearestPoly(const float* center, const float* halfExtents,
										 const btsGroundQueryQueryFilter* filter,
										 btsGroundQueryPolyRef* nearestRef, float* nearestPt, bool* isOverPoly) const
{
	btsGroundQueryAssert(m_nav);

	if (!nearestRef)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// queryPolygons below will check rest of params

	btsGroundQueryFindNearestPolyQuery query(this, center);

	btsGroundQueryStatus status = queryPolygons(center, halfExtents, filter, &query);
	if (btsGroundQueryStatusFailed(status))
		return status;

	*nearestRef = query.nearestRef();
	// Only override nearestPt if we actually found a poly so the nearest point
	// is valid.
	if (nearestPt && *nearestRef)
	{
		btsGroundQueryVcopy(nearestPt, query.nearestPoint());
		if (isOverPoly)
			*isOverPoly = query.isOverPoly();
	}

	return BTS_GROUND_QUERY_SUCCESS;
}
