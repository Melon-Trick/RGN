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
#include <float.h>
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_node_relaxation.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

namespace {
float polygonArea(const rgnGroundQueryMeshTile* tile, const rgnGroundQueryPoly* poly) {
    float area = 0.0f;
    for (int j = 2; j < poly->vertCount; ++j) {
        const float* a = rgnGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
        const float* b = rgnGroundQueryTupleAt(tile->verts, poly->verts[j-1], 3);
        const float* c = rgnGroundQueryTupleAt(tile->verts, poly->verts[j], 3);
        area += rgnGroundQueryTriArea2D(a,b,c);
    }
    return area;
}
void randomPointOnPolygon(const rgnGroundQueryMeshTile* tile, const rgnGroundQueryPoly* poly,
                          float (*frand)(), float* point) {
    const float* v = rgnGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
    float verts[3*RGN_GROUND_QUERY_VERTS_PER_POLYGON]{};
    float areas[RGN_GROUND_QUERY_VERTS_PER_POLYGON]{};
    rgnGroundQueryVcopy(verts,v);
    for (int j = 1; j < poly->vertCount; ++j) {
        v = rgnGroundQueryTupleAt(tile->verts, poly->verts[j], 3);
        rgnGroundQueryVcopy(rgnGroundQueryTupleAt(verts, j, 3),v);
    }
    const float s = frand();
    const float t = frand();
    rgnGroundQueryRandomPointInConvexPoly(verts, poly->vertCount, areas, s, t, point);
}
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findRandomPoint(const rgnGroundQueryQueryFilter* filter, float (*frand)(),
										 rgnGroundQueryPolyRef* randomRef, float* randomPt) const
{
	rgnGroundQueryAssert(m_nav);

	if (!filter || !frand || !randomRef || !randomPt)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// Randomly pick one tile. Assume that all tiles cover roughly the same area.
	const rgnGroundQueryMeshTile* tile = nullptr;
	float tsum = 0.0f;
	for (int i = 0; i < m_nav->getMaxTiles(); i++)
	{
		const rgnGroundQueryMeshTile* t = m_nav->getTile(i);
		if (!t || !t->header) continue;

		// Choose random tile using reservoir sampling.
		const float area = 1.0f; // Could be tile area too.
		tsum += area;
		const float u = frand();
		if (u*tsum <= area)
			tile = t;
	}
	if (!tile)
		return RGN_GROUND_QUERY_FAILURE;

	// Randomly pick one polygon weighted by polygon area.
	const rgnGroundQueryPoly* poly = nullptr;
	rgnGroundQueryPolyRef polyRef = 0;
	const rgnGroundQueryPolyRef base = m_nav->getPolyRefBase(tile);

	float areaSum = 0.0f;
	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		const rgnGroundQueryPoly* p = &tile->polys[i];
		// Do not return off-mesh connection polygons.
		if (p->getType() != RGN_GROUND_QUERY_POLYTYPE_GROUND)
			continue;
		// Must pass filter
		const rgnGroundQueryPolyRef ref = base | static_cast<rgnGroundQueryPolyRef>(i);
		if (!filter->passFilter(ref, tile, p))
			continue;

		// Calc area of the polygon.
		const float polyArea = polygonArea(tile, p);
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
		return RGN_GROUND_QUERY_FAILURE;

	// Randomly pick point on polygon.
	float pt[3]{};
	randomPointOnPolygon(tile, poly, frand, pt);

	const rgnGroundQueryStatus projectionStatus = closestPointOnPoly(polyRef, pt, pt, nullptr);
	if (rgnGroundQueryStatusFailed(projectionStatus))
		return projectionStatus;

	rgnGroundQueryVcopy(randomPt, pt);
	*randomRef = polyRef;

	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findRandomPointAroundCircle(rgnGroundQueryPolyRef startRef, const float* centerPos, const float maxRadius,
													 const rgnGroundQueryQueryFilter* filter, float (*frand)(),
													 rgnGroundQueryPolyRef* randomRef, float* randomPt) const
{
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_nodePool);
	rgnGroundQueryAssert(m_openList);

	// Validate input
	if (!m_nav->isValidPolyRef(startRef) ||
		!centerPos || !rgnGroundQueryVisfinite(centerPos) ||
		maxRadius < 0 || !rgnGroundQueryMathIsfinite(maxRadius) ||
		!filter || !frand || !randomRef || !randomPt)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	const rgnGroundQueryMeshTile* startTile = nullptr;
	const rgnGroundQueryPoly* startPoly = nullptr;
	m_nav->getTileAndPolyByRefUnsafe(startRef, &startTile, &startPoly);
	if (!filter->passFilter(startRef, startTile, startPoly))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	m_nodePool->clear();
	m_openList->clear();

	rgnGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	if (!startNode)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_NODES;
	rgnGroundQueryVcopy(startNode->pos, centerPos);
	startNode->setParentIndex(0);
	startNode->cost = 0.0f;
	startNode->total = 0.0f;
	startNode->id = startRef;
	startNode->setFlags(RGN_GROUND_QUERY_NODE_OPEN);
	m_openList->push(startNode);

	rgnGroundQueryStatus status = RGN_GROUND_QUERY_SUCCESS;

	const float radiusSqr = rgnGroundQuerySqr(maxRadius);
	float areaSum = 0.0f;

	const rgnGroundQueryMeshTile* randomTile = nullptr;
	const rgnGroundQueryPoly* randomPoly = nullptr;
	rgnGroundQueryPolyRef randomPolyRef = 0;

	while (!m_openList->empty())
	{
		rgnGroundQueryNode* bestNode = m_openList->pop();
		bestNode->clearFlags(RGN_GROUND_QUERY_NODE_OPEN);
		bestNode->addFlags(RGN_GROUND_QUERY_NODE_CLOSED);

		// Get poly and tile.
		// The API input has been checked already, skip checking internal data.
		const rgnGroundQueryPolyRef bestRef = bestNode->id;
		const rgnGroundQueryMeshTile* bestTile = nullptr;
		const rgnGroundQueryPoly* bestPoly = nullptr;
		m_nav->getTileAndPolyByRefUnsafe(bestRef, &bestTile, &bestPoly);

		// Place random locations on on ground.
		if (bestPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_GROUND)
		{
			// Calc area of the polygon.
			const float polyArea = polygonArea(bestTile, bestPoly);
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
		rgnGroundQueryPolyRef parentRef = 0;
		if (bestNode->pidx)
			parentRef = m_nodePool->getNodeRefAtIdx(bestNode->pidx);

		for (unsigned int i = bestPoly->firstLink; i != RGN_GROUND_QUERY_NULL_LINK; i = bestTile->links[i].next)
		{
			const rgnGroundQueryLink* link = &bestTile->links[i];
			rgnGroundQueryPolyRef neighbourRef = link->ref;
			// Skip invalid neighbours and do not follow back to parent.
			if (!neighbourRef || neighbourRef == parentRef)
				continue;

			// Expand to neighbour
			const rgnGroundQueryMeshTile* neighbourTile = nullptr;
			const rgnGroundQueryPoly* neighbourPoly = nullptr;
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
			float distSqr = rgnGroundQueryDistancePtSegSqr2D(centerPos, va, vb, tseg);
			if (distSqr > radiusSqr)
				continue;

			rgnGroundQueryNode* neighbourNode = m_nodePool->getNode(neighbourRef);
			if (!neighbourNode)
			{
				status |= RGN_GROUND_QUERY_OUT_OF_NODES;
				continue;
			}

			if (neighbourNode->flags & RGN_GROUND_QUERY_NODE_CLOSED)
				continue;

			// Cost
			if (neighbourNode->flags == 0)
				rgnGroundQueryVlerp(neighbourNode->pos, va, vb, 0.5f);

			const float total = bestNode->total + rgnGroundQueryVdist(bestNode->pos, neighbourNode->pos);

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;

			rgnGroundQueryRelaxNode(*m_nodePool, *m_openList, *neighbourNode,
									neighbourRef, *bestNode, total);
		}
	}

	if (!randomPoly)
		return RGN_GROUND_QUERY_FAILURE;

	// Randomly pick point on polygon.
	float pt[3]{};
	randomPointOnPolygon(randomTile, randomPoly, frand, pt);

	const rgnGroundQueryStatus projectionStatus = closestPointOnPoly(randomPolyRef, pt, pt, nullptr);
	if (rgnGroundQueryStatusFailed(projectionStatus))
		return projectionStatus;

	rgnGroundQueryVcopy(randomPt, pt);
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
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::closestPointOnPoly(rgnGroundQueryPolyRef ref, const float* pos, float* closest, bool* posOverPoly) const
{
	rgnGroundQueryAssert(m_nav);
	if (!m_nav->isValidPolyRef(ref) ||
		!pos || !rgnGroundQueryVisfinite(pos) ||
		!closest)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	m_nav->closestPointOnPoly(ref, pos, closest, posOverPoly);
	return RGN_GROUND_QUERY_SUCCESS;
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
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::closestPointOnPolyBoundary(rgnGroundQueryPolyRef ref, const float* pos, float* closest) const
{
	rgnGroundQueryAssert(m_nav);

	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(ref, &tile, &poly)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	if (!pos || !rgnGroundQueryVisfinite(pos) || !closest)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// Collect vertices.
	float verts[RGN_GROUND_QUERY_VERTS_PER_POLYGON*3]{};
	float edged[RGN_GROUND_QUERY_VERTS_PER_POLYGON]{};
	float edget[RGN_GROUND_QUERY_VERTS_PER_POLYGON]{};
	int nv = 0;
	for (int i = 0; i < static_cast<int>(poly->vertCount); ++i)
	{
		rgnGroundQueryVcopy(rgnGroundQueryTupleAt(verts, nv, 3),
			rgnGroundQueryTupleAt(tile->verts, poly->verts[i], 3));
		nv++;
	}

	bool inside = rgnGroundQueryDistancePtPolyEdgesSqr(pos, verts, nv, edged, edget);
	if (inside)
	{
		// Point is inside the polygon, return the point.
		rgnGroundQueryVcopy(closest, pos);
	}
	else
	{
		// Point is outside the polygon, rgnGroundQueryClamp to nearest edge.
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
		const float* va = rgnGroundQueryTupleAt(verts, imin, 3);
		const float* vb = rgnGroundQueryTupleAt(verts, (imin+1)%nv, 3);
		rgnGroundQueryVlerp(closest, va, vb, edget[imin]);
	}

	return RGN_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// Will return #RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM if the provided position is outside the xz-bounds
/// of the polygon.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getPolyHeight(rgnGroundQueryPolyRef ref, const float* pos, float* height) const
{
	rgnGroundQueryAssert(m_nav);

	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(ref, &tile, &poly)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	if (!pos || !rgnGroundQueryVisfinite2D(pos))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// We used to return success for offmesh connections, but the
	// getPolyHeight in RGN Ground QueryNavMesh does not do this, so special
	// case it here.
	if (poly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
	{
		const float* v0 = rgnGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
		const float* v1 = rgnGroundQueryTupleAt(tile->verts, poly->verts[1], 3);
		float t = 0.0f;
		rgnGroundQueryDistancePtSegSqr2D(pos, v0, v1, t);
		if (height)
			*height = v0[1] + (v1[1] - v0[1])*t;

		return RGN_GROUND_QUERY_SUCCESS;
	}

	return m_nav->getPolyHeight(tile, poly, pos, height)
		? RGN_GROUND_QUERY_SUCCESS
		: RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
}

namespace
{
class rgnGroundQueryFindNearestPolyQuery final : public rgnGroundQueryPolyQuery
{
	const rgnGroundQueryNavMeshQuery* m_query;
	const float* m_center;
	float m_nearestDistanceSqr{FLT_MAX};
	rgnGroundQueryPolyRef m_nearestRef{0};
	float m_nearestPoint[3]{};
	bool m_overPoly{false};

public:
	rgnGroundQueryFindNearestPolyQuery(const rgnGroundQueryNavMeshQuery* query, const float* center)
		: m_query(query), m_center(center)
	{
	}

	~rgnGroundQueryFindNearestPolyQuery() override = default;
	rgnGroundQueryFindNearestPolyQuery(const rgnGroundQueryFindNearestPolyQuery&) = delete;
	rgnGroundQueryFindNearestPolyQuery& operator=(const rgnGroundQueryFindNearestPolyQuery&) = delete;
	rgnGroundQueryFindNearestPolyQuery(rgnGroundQueryFindNearestPolyQuery&&) = delete;
	rgnGroundQueryFindNearestPolyQuery& operator=(rgnGroundQueryFindNearestPolyQuery&&) = delete;

	rgnGroundQueryPolyRef nearestRef() const { return m_nearestRef; }
	const float* nearestPoint() const { return m_nearestPoint; }
	bool isOverPoly() const { return m_overPoly; }

	void process(const rgnGroundQueryMeshTile* tile, rgnGroundQueryPoly** polys,
		rgnGroundQueryPolyRef* refs, int count) override
	{
		rgnGroundQueryIgnoreUnused(polys);

		for (int i = 0; i < count; ++i)
		{
			rgnGroundQueryPolyRef ref = refs[i];
			float closestPtPoly[3]{};
			float diff[3]{};
			bool posOverPoly = false;
			float d = 0.0f;
			if (rgnGroundQueryStatusFailed(
					m_query->closestPointOnPoly(ref, m_center, closestPtPoly, &posOverPoly)))
				continue;

			// If a point is directly over a polygon and closer than
			// climb height, favor that instead of straight line nearest point.
			rgnGroundQueryVsub(diff, m_center, closestPtPoly);
			if (posOverPoly)
			{
				d = rgnGroundQueryAbs(diff[1]) - tile->header->walkableClimb;
				d = d > 0 ? d*d : 0;
			}
			else
			{
				d = rgnGroundQueryVlenSqr(diff);
			}

			if (d < m_nearestDistanceSqr)
			{
				rgnGroundQueryVcopy(m_nearestPoint, closestPtPoly);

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
/// return #RGN_GROUND_QUERY_SUCCESS, but @p nearestRef will be zero. So if in doubt, check
/// @p nearestRef before using @p nearestPt.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findNearestPoly(const float* center, const float* halfExtents,
										 const rgnGroundQueryQueryFilter* filter,
										 rgnGroundQueryPolyRef* nearestRef, float* nearestPt) const
{
	return findNearestPoly(center, halfExtents, filter, nearestRef, nearestPt, nullptr);
}

// If center and nearestPt point to an equal position, isOverPoly will be true;
// however there's also a special case of climb height inside the polygon (see rgnGroundQueryFindNearestPolyQuery)
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findNearestPoly(const float* center, const float* halfExtents,
										 const rgnGroundQueryQueryFilter* filter,
										 rgnGroundQueryPolyRef* nearestRef, float* nearestPt, bool* isOverPoly) const
{
	rgnGroundQueryAssert(m_nav);

	if (!nearestRef)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// queryPolygons below will check rest of params

	rgnGroundQueryFindNearestPolyQuery query(this, center);

	rgnGroundQueryStatus status = queryPolygons(center, halfExtents, filter, &query);
	if (rgnGroundQueryStatusFailed(status))
		return status;

	*nearestRef = query.nearestRef();
	// Only override nearestPt if we actually found a poly so the nearest point
	// is valid.
	if (nearestPt && *nearestRef)
	{
		rgnGroundQueryVcopy(nearestPt, query.nearestPoint());
		if (isOverPoly)
			*isOverPoly = query.isOverPoly();
	}

	return RGN_GROUND_QUERY_SUCCESS;
}
