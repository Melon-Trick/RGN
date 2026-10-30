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
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

namespace
{
struct rgnGroundQueryDijkstraResults
{
	rgnGroundQueryPolyRef* refs;
	rgnGroundQueryPolyRef* parents;
	float* costs;
	int maximum;
};

template <typename ResolvePortal, typename AcceptPortal>
rgnGroundQueryStatus rgnGroundQueryRunDijkstra(const rgnGroundQueryNavMesh* nav,
											rgnGroundQueryNodePool* nodePool,
											rgnGroundQueryNodeQueue* openList,
											rgnGroundQueryPolyRef startRef,
											const float* center,
											const rgnGroundQueryQueryFilter* filter,
											rgnGroundQueryDijkstraResults output,
											int* resultCount,
											ResolvePortal&& resolvePortal,
											AcceptPortal&& acceptPortal)
{
	nodePool->clear();
	openList->clear();
	rgnGroundQueryNode* startNode = nodePool->getNode(startRef);
	if (!startNode)
	{
		*resultCount = 0;
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_NODES;
	}

	rgnGroundQueryVcopy(startNode->pos, center);
	startNode->setParentIndex(0);
	startNode->cost = 0.0F;
	startNode->total = 0.0F;
	startNode->id = startRef;
	startNode->setFlags(RGN_GROUND_QUERY_NODE_OPEN);
	openList->push(startNode);

	rgnGroundQueryStatus status = RGN_GROUND_QUERY_SUCCESS;
	int count = 0;
	while (!openList->empty())
	{
		rgnGroundQueryNode* bestNode = openList->pop();
		bestNode->clearFlags(RGN_GROUND_QUERY_NODE_OPEN);
		bestNode->addFlags(RGN_GROUND_QUERY_NODE_CLOSED);
		const rgnGroundQueryPolyRef bestRef = bestNode->id;
		const rgnGroundQueryMeshTile* bestTile = nullptr;
		const rgnGroundQueryPoly* bestPoly = nullptr;
		nav->getTileAndPolyByRefUnsafe(bestRef, &bestTile, &bestPoly);

		rgnGroundQueryPolyRef parentRef = 0;
		const rgnGroundQueryMeshTile* parentTile = nullptr;
		const rgnGroundQueryPoly* parentPoly = nullptr;
		if (bestNode->pidx)
			parentRef = nodePool->getNodeRefAtIdx(bestNode->pidx);
		if (parentRef)
			nav->getTileAndPolyByRefUnsafe(parentRef, &parentTile, &parentPoly);

		if (count < output.maximum)
		{
			if (output.refs)
				output.refs[count] = bestRef;
			if (output.parents)
				output.parents[count] = parentRef;
			if (output.costs)
				output.costs[count] = bestNode->total;
			++count;
		}
		else
		{
			status |= RGN_GROUND_QUERY_BUFFER_TOO_SMALL;
		}

		for (unsigned int index = bestPoly->firstLink;
			 index != RGN_GROUND_QUERY_NULL_LINK;
			 index = bestTile->links[index].next)
		{
			const rgnGroundQueryPolyRef neighbourRef = bestTile->links[index].ref;
			if (!neighbourRef || neighbourRef == parentRef)
				continue;
			const rgnGroundQueryMeshTile* neighbourTile = nullptr;
			const rgnGroundQueryPoly* neighbourPoly = nullptr;
			nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);
			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;
			float portalStart[3]{};
			float portalEnd[3]{};
			if (!resolvePortal(bestRef, bestPoly, bestTile, neighbourRef, neighbourPoly,
							 neighbourTile, portalStart, portalEnd)
				|| !acceptPortal(portalStart, portalEnd))
				continue;

			rgnGroundQueryNode* neighbourNode = nodePool->getNode(neighbourRef);
			if (!neighbourNode)
			{
				status |= RGN_GROUND_QUERY_OUT_OF_NODES;
				continue;
			}
			if (neighbourNode->flags & RGN_GROUND_QUERY_NODE_CLOSED)
				continue;
			if (neighbourNode->flags == 0)
				rgnGroundQueryVlerp(neighbourNode->pos, portalStart, portalEnd, 0.5f);
			const float cost = filter->getCost(
				bestNode->pos, neighbourNode->pos,
				parentRef, parentTile, parentPoly,
				bestRef, bestTile, bestPoly,
				neighbourRef, neighbourTile, neighbourPoly);
			const float total = bestNode->total + cost;
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN)
				&& total >= neighbourNode->total)
				continue;
			neighbourNode->id = neighbourRef;
			neighbourNode->setParentIndex(nodePool->getNodeIdx(bestNode));
			neighbourNode->total = total;
			if (neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN)
				openList->modify(neighbourNode);
			else
			{
				neighbourNode->setFlags(RGN_GROUND_QUERY_NODE_OPEN);
				openList->push(neighbourNode);
			}
		}
	}
	*resultCount = count;
	return status;
}
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findPolysAroundCircle(rgnGroundQueryPolyRef startRef, const float* centerPos, const float radius,
											   const rgnGroundQueryQueryFilter* filter,
											   rgnGroundQueryPolyRef* resultRef, rgnGroundQueryPolyRef* resultParent, float* resultCost,
											   int* resultCount, const int maxResult) const
{
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_nodePool);
	rgnGroundQueryAssert(m_openList);

	if (!resultCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*resultCount = 0;

	if (!m_nav->isValidPolyRef(startRef) ||
		!centerPos || !rgnGroundQueryVisfinite(centerPos) ||
		radius < 0 || !rgnGroundQueryMathIsfinite(radius) ||
		!filter || maxResult < 0 || (!resultRef && !resultParent && !resultCost))
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	const float radiusSqr = rgnGroundQuerySqr(radius);
	return rgnGroundQueryRunDijkstra(
		m_nav, m_nodePool, m_openList, startRef, centerPos, filter,
		{resultRef, resultParent, resultCost, maxResult}, resultCount,
		[this](rgnGroundQueryPolyRef fromRef, const rgnGroundQueryPoly* fromPoly,
			   const rgnGroundQueryMeshTile* fromTile, rgnGroundQueryPolyRef toRef,
			   const rgnGroundQueryPoly* toPoly, const rgnGroundQueryMeshTile* toTile,
			   float* start, float* end) {
			return getPortalPoints(fromRef, fromPoly, fromTile, toRef, toPoly, toTile,
							   start, end);
		},
		[centerPos, radiusSqr](const float* start, const float* end) {
			float segment = 0.0F;
			return rgnGroundQueryDistancePtSegSqr2D(centerPos, start, end, segment)
				   <= radiusSqr;
		});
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
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findPolysAroundShape(rgnGroundQueryPolyRef startRef, const float* verts, const int nverts,
											  const rgnGroundQueryQueryFilter* filter,
											  rgnGroundQueryPolyRef* resultRef, rgnGroundQueryPolyRef* resultParent, float* resultCost,
											  int* resultCount, const int maxResult) const
{
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_nodePool);
	rgnGroundQueryAssert(m_openList);

	if (!resultCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*resultCount = 0;

	if (!m_nav->isValidPolyRef(startRef) ||
		!verts || nverts < 3 ||
		!filter || maxResult < 0 || (!resultRef && !resultParent && !resultCost))
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	float centerPos[3]{};
	for (int i = 0; i < nverts; ++i)
		rgnGroundQueryVadd(centerPos, centerPos, rgnGroundQueryTupleAt(verts, i, 3));
	rgnGroundQueryVscale(centerPos,centerPos,1.0f/static_cast<float>(nverts));
	return rgnGroundQueryRunDijkstra(
		m_nav, m_nodePool, m_openList, startRef, centerPos, filter,
		{resultRef, resultParent, resultCost, maxResult}, resultCount,
		[this](rgnGroundQueryPolyRef fromRef, const rgnGroundQueryPoly* fromPoly,
			   const rgnGroundQueryMeshTile* fromTile, rgnGroundQueryPolyRef toRef,
			   const rgnGroundQueryPoly* toPoly, const rgnGroundQueryMeshTile* toTile,
			   float* start, float* end) {
			return getPortalPoints(fromRef, fromPoly, fromTile, toRef, toPoly, toTile,
							   start, end);
		},
		[verts, nverts](const float* start, const float* end) {
			float minimum = 0.0F;
			float maximum = 0.0F;
			int minimumSegment = 0;
			int maximumSegment = 0;
			return rgnGroundQueryIntersectSegmentPoly2D(
					   start, end, verts, nverts, minimum, maximum, minimumSegment,
					   maximumSegment)
				   && minimum <= 1.0f && maximum >= 0.0f;
		});
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getPathFromDijkstraSearch(rgnGroundQueryPolyRef endRef, rgnGroundQueryPolyRef* path, int* pathCount, int maxPath) const
{
	if (!m_nav->isValidPolyRef(endRef) || !path || !pathCount || maxPath < 0)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*pathCount = 0;

	rgnGroundQueryNode* endNode = nullptr;
	if (m_nodePool->findNodes(endRef, &endNode, 1) != 1 ||
		(endNode->flags & RGN_GROUND_QUERY_NODE_CLOSED) == 0)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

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
