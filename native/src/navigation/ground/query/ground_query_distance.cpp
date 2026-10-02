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
#include "ground_query_node_relaxation.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findDistanceToWall(rgnGroundQueryPolyRef startRef, const float* centerPos, const float maxRadius,
											const rgnGroundQueryQueryFilter* filter,
											float* hitDist, float* hitPos, float* hitNormal) const
{
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_nodePool);
	rgnGroundQueryAssert(m_openList);

	// Validate input
	if (!m_nav->isValidPolyRef(startRef) ||
		!centerPos || !rgnGroundQueryVisfinite(centerPos) ||
		maxRadius < 0 || !rgnGroundQueryMathIsfinite(maxRadius) ||
		!filter || !hitDist || !hitPos || !hitNormal)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	m_nodePool->clear();
	m_openList->clear();

	rgnGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	if (!startNode)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_NODES;

	rgnGroundQueryVcopy(startNode->pos, centerPos);
	startNode->setParentIndex(0);
	startNode->cost = 0.0F;
	startNode->total = 0.0F;
	startNode->id = startRef;
	startNode->setFlags(RGN_GROUND_QUERY_NODE_OPEN);
	m_openList->push(startNode);

	float radiusSqr = rgnGroundQuerySqr(maxRadius);
	rgnGroundQueryVcopy(hitPos, centerPos);
	rgnGroundQueryVset(hitNormal, 0.0F, 0.0F, 0.0F);

	rgnGroundQueryStatus status = RGN_GROUND_QUERY_SUCCESS;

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

		// Get parent poly and tile.
		rgnGroundQueryPolyRef parentRef = 0;
		const rgnGroundQueryMeshTile* parentTile = nullptr;
		const rgnGroundQueryPoly* parentPoly = nullptr;
		if (bestNode->pidx)
			parentRef = m_nodePool->getNodeRefAtIdx(bestNode->pidx);
		if (parentRef)
			m_nav->getTileAndPolyByRefUnsafe(parentRef, &parentTile, &parentPoly);

		// Hit test walls.
		for (int i = 0, j = static_cast<int>(bestPoly->vertCount)-1; i < static_cast<int>(bestPoly->vertCount); j = i++)
		{
			// Skip non-solid edges.
			if (bestPoly->neis[j] & RGN_GROUND_QUERY_EXT_LINK)
			{
				// Tile border.
				bool solid = true;
				for (unsigned int k = bestPoly->firstLink; k != RGN_GROUND_QUERY_NULL_LINK; k = bestTile->links[k].next)
				{
					const rgnGroundQueryLink* link = &bestTile->links[k];
					if (link->edge == j)
					{
						if (link->ref != 0)
						{
							const rgnGroundQueryMeshTile* neiTile = nullptr;
							const rgnGroundQueryPoly* neiPoly = nullptr;
							m_nav->getTileAndPolyByRefUnsafe(link->ref, &neiTile, &neiPoly);
							if (filter->passFilter(link->ref, neiTile, neiPoly))
								solid = false;
						}
						break;
					}
				}
				if (!solid) continue;
			}
			else if (bestPoly->neis[j])
			{
				// Internal edge
				const unsigned int idx = static_cast<unsigned int>(bestPoly->neis[j]-1);
				const rgnGroundQueryPolyRef ref = m_nav->getPolyRefBase(bestTile) | idx;
				if (filter->passFilter(ref, bestTile, &bestTile->polys[idx]))
					continue;
			}

			// Calc distance to the edge.
			const float* vj = rgnGroundQueryTupleAt(bestTile->verts, bestPoly->verts[j], 3);
			const float* vi = rgnGroundQueryTupleAt(bestTile->verts, bestPoly->verts[i], 3);
			float tseg = 0.0F;
			float distSqr = rgnGroundQueryDistancePtSegSqr2D(centerPos, vj, vi, tseg);

			// Edge is too far, skip.
			if (distSqr > radiusSqr)
				continue;

			// Hit wall, update radius.
			radiusSqr = distSqr;
			// Calculate hit pos.
			hitPos[0] = vj[0] + (vi[0] - vj[0])*tseg;
			hitPos[1] = vj[1] + (vi[1] - vj[1])*tseg;
			hitPos[2] = vj[2] + (vi[2] - vj[2])*tseg;
		}

		for (unsigned int i = bestPoly->firstLink; i != RGN_GROUND_QUERY_NULL_LINK; i = bestTile->links[i].next)
		{
			const rgnGroundQueryLink* link = &bestTile->links[i];
			rgnGroundQueryPolyRef neighbourRef = link->ref;
			// Skip invalid neighbours and do not follow back to parent.
			if (!neighbourRef || neighbourRef == parentRef)
				continue;

			// Expand to neighbour.
			const rgnGroundQueryMeshTile* neighbourTile = nullptr;
			const rgnGroundQueryPoly* neighbourPoly = nullptr;
			m_nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);

			// Skip off-mesh connections.
			if (neighbourPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
				continue;

			// Calc distance to the edge.
			const float* va = rgnGroundQueryTupleAt(bestTile->verts, bestPoly->verts[link->edge], 3);
			const float* vb = rgnGroundQueryTupleAt(
				bestTile->verts, bestPoly->verts[(link->edge + 1U) % bestPoly->vertCount], 3);
			float tseg = 0.0F;
			float distSqr = rgnGroundQueryDistancePtSegSqr2D(centerPos, va, vb, tseg);

			// If the circle is not touching the next polygon, skip it.
			if (distSqr > radiusSqr)
				continue;

			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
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
			{
				getEdgeMidPoint(bestRef, bestPoly, bestTile,
								neighbourRef, neighbourPoly, neighbourTile, neighbourNode->pos);
			}

			const float total = bestNode->total + rgnGroundQueryVdist(bestNode->pos, neighbourNode->pos);

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;

			rgnGroundQueryRelaxNode(*m_nodePool, *m_openList, *neighbourNode,
									neighbourRef, *bestNode, total);
		}
	}

	// Calc hit normal.
	rgnGroundQueryVsub(hitNormal, centerPos, hitPos);
	rgnGroundQueryVnormalize(hitNormal);

	*hitDist = rgnGroundQueryMathSqrtf(radiusSqr);

	return status;
}

bool rgnGroundQueryNavMeshQuery::isValidPolyRef(rgnGroundQueryPolyRef ref, const rgnGroundQueryQueryFilter* filter) const
{
	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	rgnGroundQueryStatus status = m_nav->getTileAndPolyByRef(ref, &tile, &poly);
	// If cannot get polygon, assume it does not exists and boundary is invalid.
	if (rgnGroundQueryStatusFailed(status))
		return false;
	// If cannot pass filter, assume flags has changed and boundary is invalid.
	if (!filter->passFilter(ref, tile, poly))
		return false;
	return true;
}

/// @par
///
/// The closed list is the list of polygons that were fully evaluated during
/// the last navigation graph search. (A* or Dijkstra)
///
bool rgnGroundQueryNavMeshQuery::isInClosedList(rgnGroundQueryPolyRef ref) const
{
	if (!m_nodePool) return false;

	rgnGroundQueryNode* nodes[RGN_GROUND_QUERY_MAX_STATES_PER_NODE]{};
	const unsigned int n = m_nodePool->findNodes(
		ref, nodes, RGN_GROUND_QUERY_MAX_STATES_PER_NODE);

	for (unsigned int i = 0; i < n; ++i)
	{
		if (nodes[i]->flags & RGN_GROUND_QUERY_NODE_CLOSED)
			return true;
	}

	return false;
}
