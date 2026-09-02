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
#include <string.h>
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_allocation.h"
#include "ground_query_assertions.h"
#include <new>

btsGroundQueryStatus btsGroundQueryNavMeshQuery::findPolysAroundCircle(btsGroundQueryPolyRef startRef, const float* centerPos, const float radius,
											   const btsGroundQueryQueryFilter* filter,
											   btsGroundQueryPolyRef* resultRef, btsGroundQueryPolyRef* resultParent, float* resultCost,
											   int* resultCount, const int maxResult) const
{
	btsGroundQueryAssert(m_nav);
	btsGroundQueryAssert(m_nodePool);
	btsGroundQueryAssert(m_openList);

	if (!resultCount)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	*resultCount = 0;

	if (!m_nav->isValidPolyRef(startRef) ||
		!centerPos || !btsGroundQueryVisfinite(centerPos) ||
		radius < 0 || !btsGroundQueryMathIsfinite(radius) ||
		!filter || maxResult < 0)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	m_nodePool->clear();
	m_openList->clear();

	btsGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	btsGroundQueryVcopy(startNode->pos, centerPos);
	startNode->pidx = 0;
	startNode->cost = 0;
	startNode->total = 0;
	startNode->id = startRef;
	startNode->flags = BTS_GROUND_QUERY_NODE_OPEN;
	m_openList->push(startNode);

	btsGroundQueryStatus status = BTS_GROUND_QUERY_SUCCESS;

	int n = 0;

	const float radiusSqr = btsGroundQuerySqr(radius);

	while (!m_openList->empty())
	{
		btsGroundQueryNode* bestNode = m_openList->pop();
		bestNode->flags &= ~BTS_GROUND_QUERY_NODE_OPEN;
		bestNode->flags |= BTS_GROUND_QUERY_NODE_CLOSED;

		// Get poly and tile.
		// The API input has been checked already, skip checking internal data.
		const btsGroundQueryPolyRef bestRef = bestNode->id;
		const btsGroundQueryMeshTile* bestTile = 0;
		const btsGroundQueryPoly* bestPoly = 0;
		m_nav->getTileAndPolyByRefUnsafe(bestRef, &bestTile, &bestPoly);

		// Get parent poly and tile.
		btsGroundQueryPolyRef parentRef = 0;
		const btsGroundQueryMeshTile* parentTile = 0;
		const btsGroundQueryPoly* parentPoly = 0;
		if (bestNode->pidx)
			parentRef = m_nodePool->getNodeRefAtIdx(bestNode->pidx);
		if (parentRef)
			m_nav->getTileAndPolyByRefUnsafe(parentRef, &parentTile, &parentPoly);

		if (n < maxResult)
		{
			if (resultRef)
				resultRef[n] = bestRef;
			if (resultParent)
				resultParent[n] = parentRef;
			if (resultCost)
				resultCost[n] = bestNode->total;
			++n;
		}
		else
		{
			status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
		}

		for (unsigned int i = bestPoly->firstLink; i != BTS_GROUND_QUERY_NULL_LINK; i = bestTile->links[i].next)
		{
			const btsGroundQueryLink* link = &bestTile->links[i];
			btsGroundQueryPolyRef neighbourRef = link->ref;
			// Skip invalid neighbours and do not follow back to parent.
			if (!neighbourRef || neighbourRef == parentRef)
				continue;

			// Expand to neighbour
			const btsGroundQueryMeshTile* neighbourTile = 0;
			const btsGroundQueryPoly* neighbourPoly = 0;
			m_nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);

			// Do not advance if the polygon is excluded by the filter.
			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;

			// Find edge and calc distance to the edge.
			float va[3], vb[3];
			if (!getPortalPoints(bestRef, bestPoly, bestTile, neighbourRef, neighbourPoly, neighbourTile, va, vb))
				continue;

			// If the circle is not touching the next polygon, skip it.
			float tseg;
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

			float cost = filter->getCost(
				bestNode->pos, neighbourNode->pos,
				parentRef, parentTile, parentPoly,
				bestRef, bestTile, bestPoly,
				neighbourRef, neighbourTile, neighbourPoly);

			const float total = bestNode->total + cost;

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & BTS_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;

			neighbourNode->id = neighbourRef;
			neighbourNode->pidx = m_nodePool->getNodeIdx(bestNode);
			neighbourNode->total = total;

			if (neighbourNode->flags & BTS_GROUND_QUERY_NODE_OPEN)
			{
				m_openList->modify(neighbourNode);
			}
			else
			{
				neighbourNode->flags = BTS_GROUND_QUERY_NODE_OPEN;
				m_openList->push(neighbourNode);
			}
		}
	}

	*resultCount = n;

	return status;
}

/// @par
///
/// The order of the result set is from least to highest cost.
///
/// At least one result array must be provided.
///
/// A common use case for this method is to perform Dijkstra searches.
/// Candidate polygons are found by searching the graph beginning at the start
/// polygon.
///
/// The same intersection test restrictions that apply to findPolysAroundCircle()
/// method apply to this method.
///
/// The 3D centroid of the search polygon is used as the start position for cost
/// calculations.
///
/// Intersection tests occur in 2D. All polygons are projected onto the
/// xz-plane. So the y-values of the vertices do not effect intersection tests.
///
/// If the result arrays are is too small to hold the entire result set, they will
/// be filled to capacity.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::findPolysAroundShape(btsGroundQueryPolyRef startRef, const float* verts, const int nverts,
											  const btsGroundQueryQueryFilter* filter,
											  btsGroundQueryPolyRef* resultRef, btsGroundQueryPolyRef* resultParent, float* resultCost,
											  int* resultCount, const int maxResult) const
{
	btsGroundQueryAssert(m_nav);
	btsGroundQueryAssert(m_nodePool);
	btsGroundQueryAssert(m_openList);

	if (!resultCount)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	*resultCount = 0;

	if (!m_nav->isValidPolyRef(startRef) ||
		!verts || nverts < 3 ||
		!filter || maxResult < 0)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	// Validate input
	if (!startRef || !m_nav->isValidPolyRef(startRef))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	m_nodePool->clear();
	m_openList->clear();

	float centerPos[3] = {0,0,0};
	for (int i = 0; i < nverts; ++i)
		btsGroundQueryVadd(centerPos,centerPos,&verts[i*3]);
	btsGroundQueryVscale(centerPos,centerPos,1.0f/nverts);

	btsGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	btsGroundQueryVcopy(startNode->pos, centerPos);
	startNode->pidx = 0;
	startNode->cost = 0;
	startNode->total = 0;
	startNode->id = startRef;
	startNode->flags = BTS_GROUND_QUERY_NODE_OPEN;
	m_openList->push(startNode);

	btsGroundQueryStatus status = BTS_GROUND_QUERY_SUCCESS;

	int n = 0;

	while (!m_openList->empty())
	{
		btsGroundQueryNode* bestNode = m_openList->pop();
		bestNode->flags &= ~BTS_GROUND_QUERY_NODE_OPEN;
		bestNode->flags |= BTS_GROUND_QUERY_NODE_CLOSED;

		// Get poly and tile.
		// The API input has been checked already, skip checking internal data.
		const btsGroundQueryPolyRef bestRef = bestNode->id;
		const btsGroundQueryMeshTile* bestTile = 0;
		const btsGroundQueryPoly* bestPoly = 0;
		m_nav->getTileAndPolyByRefUnsafe(bestRef, &bestTile, &bestPoly);

		// Get parent poly and tile.
		btsGroundQueryPolyRef parentRef = 0;
		const btsGroundQueryMeshTile* parentTile = 0;
		const btsGroundQueryPoly* parentPoly = 0;
		if (bestNode->pidx)
			parentRef = m_nodePool->getNodeRefAtIdx(bestNode->pidx);
		if (parentRef)
			m_nav->getTileAndPolyByRefUnsafe(parentRef, &parentTile, &parentPoly);

		if (n < maxResult)
		{
			if (resultRef)
				resultRef[n] = bestRef;
			if (resultParent)
				resultParent[n] = parentRef;
			if (resultCost)
				resultCost[n] = bestNode->total;

			++n;
		}
		else
		{
			status |= BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
		}

		for (unsigned int i = bestPoly->firstLink; i != BTS_GROUND_QUERY_NULL_LINK; i = bestTile->links[i].next)
		{
			const btsGroundQueryLink* link = &bestTile->links[i];
			btsGroundQueryPolyRef neighbourRef = link->ref;
			// Skip invalid neighbours and do not follow back to parent.
			if (!neighbourRef || neighbourRef == parentRef)
				continue;

			// Expand to neighbour
			const btsGroundQueryMeshTile* neighbourTile = 0;
			const btsGroundQueryPoly* neighbourPoly = 0;
			m_nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);

			// Do not advance if the polygon is excluded by the filter.
			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;

			// Find edge and calc distance to the edge.
			float va[3], vb[3];
			if (!getPortalPoints(bestRef, bestPoly, bestTile, neighbourRef, neighbourPoly, neighbourTile, va, vb))
				continue;

			// If the poly is not touching the edge to the next polygon, skip the connection it.
			float tmin, tmax;
			int segMin, segMax;
			if (!btsGroundQueryIntersectSegmentPoly2D(va, vb, verts, nverts, tmin, tmax, segMin, segMax))
				continue;
			if (tmin > 1.0f || tmax < 0.0f)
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

			float cost = filter->getCost(
				bestNode->pos, neighbourNode->pos,
				parentRef, parentTile, parentPoly,
				bestRef, bestTile, bestPoly,
				neighbourRef, neighbourTile, neighbourPoly);

			const float total = bestNode->total + cost;

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & BTS_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;

			neighbourNode->id = neighbourRef;
			neighbourNode->pidx = m_nodePool->getNodeIdx(bestNode);
			neighbourNode->total = total;

			if (neighbourNode->flags & BTS_GROUND_QUERY_NODE_OPEN)
			{
				m_openList->modify(neighbourNode);
			}
			else
			{
				neighbourNode->flags = BTS_GROUND_QUERY_NODE_OPEN;
				m_openList->push(neighbourNode);
			}
		}
	}

	*resultCount = n;

	return status;
}

btsGroundQueryStatus btsGroundQueryNavMeshQuery::getPathFromDijkstraSearch(btsGroundQueryPolyRef endRef, btsGroundQueryPolyRef* path, int* pathCount, int maxPath) const
{
	if (!m_nav->isValidPolyRef(endRef) || !path || !pathCount || maxPath < 0)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	*pathCount = 0;

	btsGroundQueryNode* endNode;
	if (m_nodePool->findNodes(endRef, &endNode, 1) != 1 ||
		(endNode->flags & BTS_GROUND_QUERY_NODE_CLOSED) == 0)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	return getPathToNode(endNode, path, pathCount, maxPath);
}

/// @par
///
/// This method is optimized for a small search radius and small number of result
/// polygons.
///
/// Candidate polygons are found by searching the navigation graph beginning at
/// the start polygon.
///
/// The same intersection test restrictions that apply to the findPolysAroundCircle
/// mehtod applies to this method.
///
/// The value of the center point is used as the start point for cost calculations.
/// It is not projected onto the surface of the mesh, so its y-value will effect
/// the costs.
///
/// Intersection tests occur in 2D. All polygons and the search circle are
/// projected onto the xz-plane. So the y-value of the center point does not
/// effect intersection tests.
///
/// If the result arrays are is too small to hold the entire result set, they will
/// be filled to capacity.
///
