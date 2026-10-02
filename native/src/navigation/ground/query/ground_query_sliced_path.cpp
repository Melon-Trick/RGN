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
#include <string.h>
#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_common.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

namespace {
constexpr float heuristicScale = 0.999F;
} // namespace

/// @par
///
/// @warning Calling any non-slice methods before calling finalizeSlicedFindPath()
/// or finalizeSlicedFindPathPartial() may result in corrupted data!
///
/// The @p filter pointer is stored and used for the duration of the sliced
/// path query.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::initSlicedFindPath(rgnGroundQueryPolyRef startRef, rgnGroundQueryPolyRef endRef,
											const float* startPos, const float* endPos,
											const rgnGroundQueryQueryFilter* filter, const unsigned int options)
{
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_nodePool);
	rgnGroundQueryAssert(m_openList);

	// Init path state.
	memset(&m_query, 0, sizeof(rgnGroundQueryQueryData));
	m_query.status = RGN_GROUND_QUERY_FAILURE;
	m_query.startRef = startRef;
	m_query.endRef = endRef;
	if (startPos)
		rgnGroundQueryVcopy(m_query.startPos, startPos);
	if (endPos)
		rgnGroundQueryVcopy(m_query.endPos, endPos);
	m_query.filter = filter;
	m_query.options = options;
	m_query.raycastLimitSqr = FLT_MAX;

	// Validate input
	if (!m_nav->isValidPolyRef(startRef) || !m_nav->isValidPolyRef(endRef) ||
		!startPos || !rgnGroundQueryVisfinite(startPos) ||
		!endPos || !rgnGroundQueryVisfinite(endPos) || !filter)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	// trade quality with performance?
	if (options & RGN_GROUND_QUERY_FINDPATH_ANY_ANGLE)
	{
		// limiting to several times the character radius yields nice results. It is not sensitive
		// so it is enough to compute it from the first tile.
		const rgnGroundQueryMeshTile* tile = m_nav->getTileByRef(startRef);
		float agentRadius = tile->header->walkableRadius;
		m_query.raycastLimitSqr = rgnGroundQuerySqr(agentRadius * RGN_GROUND_QUERY_RAY_CAST_LIMIT_PROPORTIONS);
	}

	if (startRef == endRef)
	{
		m_query.status = RGN_GROUND_QUERY_SUCCESS;
		return RGN_GROUND_QUERY_SUCCESS;
	}

	m_nodePool->clear();
	m_openList->clear();

	rgnGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	if (!startNode)
	{
		m_query.status = RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_NODES;
		return m_query.status;
	}

	rgnGroundQueryVcopy(startNode->pos, startPos);
	startNode->setParentIndex(0);
	startNode->cost = 0.0F;
	startNode->total = rgnGroundQueryVdist(startPos, endPos) * heuristicScale;
	startNode->id = startRef;
	startNode->setFlags(RGN_GROUND_QUERY_NODE_OPEN);
	m_openList->push(startNode);

	m_query.status = RGN_GROUND_QUERY_IN_PROGRESS;
	m_query.lastBestNode = startNode;
	m_query.lastBestNodeCost = startNode->total;

	return m_query.status;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::updateSlicedFindPath(const int maxIter, int* doneIters)
{
	if (!rgnGroundQueryStatusInProgress(m_query.status))
		return m_query.status;

	// Make sure the request is still valid.
	if (!m_nav->isValidPolyRef(m_query.startRef) || !m_nav->isValidPolyRef(m_query.endRef))
	{
		m_query.status = RGN_GROUND_QUERY_FAILURE;
		return RGN_GROUND_QUERY_FAILURE;
	}

	rgnGroundQueryRaycastHit rayHit{};
	rayHit.maxPath = 0;

	int iter = 0;
	while (iter < maxIter && !m_openList->empty())
	{
		iter++;

		// Remove node from open list and put it in closed list.
		rgnGroundQueryNode* bestNode = m_openList->pop();
		bestNode->clearFlags(RGN_GROUND_QUERY_NODE_OPEN);
		bestNode->addFlags(RGN_GROUND_QUERY_NODE_CLOSED);

		// Reached the goal, stop searching.
		if (bestNode->id == m_query.endRef)
		{
			m_query.lastBestNode = bestNode;
			const rgnGroundQueryStatus details = m_query.status & RGN_GROUND_QUERY_STATUS_DETAIL_MASK;
			m_query.status = RGN_GROUND_QUERY_SUCCESS | details;
			if (doneIters)
				*doneIters = iter;
			return m_query.status;
		}

		// Get current poly and tile.
		// The API input has been checked already, skip checking internal data.
		const rgnGroundQueryPolyRef bestRef = bestNode->id;
		const rgnGroundQueryMeshTile* bestTile = nullptr;
		const rgnGroundQueryPoly* bestPoly = nullptr;
		if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(bestRef, &bestTile, &bestPoly)))
		{
			// The polygon has disappeared during the sliced query, fail.
			m_query.status = RGN_GROUND_QUERY_FAILURE;
			if (doneIters)
				*doneIters = iter;
			return m_query.status;
		}

		// Get parent and grand parent poly and tile.
		rgnGroundQueryPolyRef parentRef = 0, grandpaRef = 0;
		const rgnGroundQueryMeshTile* parentTile = nullptr;
		const rgnGroundQueryPoly* parentPoly = nullptr;
		rgnGroundQueryNode* parentNode = nullptr;
		if (bestNode->pidx)
		{
			parentNode = m_nodePool->getNodeAtIdx(bestNode->pidx);
			if (!parentNode)
			{
				m_query.status = RGN_GROUND_QUERY_FAILURE;
				if (doneIters)
					*doneIters = iter;
				return m_query.status;
			}
			parentRef = parentNode != nullptr ? parentNode->id : 0;
			grandpaRef = parentNode != nullptr ? m_nodePool->getNodeRefAtIdx(parentNode->pidx) : 0;
		}
		if (parentRef)
		{
			bool invalidParent = rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(parentRef, &parentTile, &parentPoly));
			if (invalidParent || (grandpaRef && !m_nav->isValidPolyRef(grandpaRef)) )
			{
				// The polygon has disappeared during the sliced query, fail.
				m_query.status = RGN_GROUND_QUERY_FAILURE;
				if (doneIters)
					*doneIters = iter;
				return m_query.status;
			}
		}

		// decide whether to test raycast to previous nodes
		bool tryLOS = false;
		if (m_query.options & RGN_GROUND_QUERY_FINDPATH_ANY_ANGLE)
		{
			if ((parentRef != 0) && (rgnGroundQueryVdistSqr(parentNode->pos, bestNode->pos) < m_query.raycastLimitSqr))
				tryLOS = true;
		}

		for (unsigned int i = bestPoly->firstLink; i != RGN_GROUND_QUERY_NULL_LINK; i = bestTile->links[i].next)
		{
			rgnGroundQueryPolyRef neighbourRef = bestTile->links[i].ref;

			// Skip invalid ids and do not expand back to where we came from.
			if (!neighbourRef || neighbourRef == parentRef)
				continue;

			// Get neighbour poly and tile.
			// The API input has been checked already, skip checking internal data.
			const rgnGroundQueryMeshTile* neighbourTile = nullptr;
			const rgnGroundQueryPoly* neighbourPoly = nullptr;
			m_nav->getTileAndPolyByRefUnsafe(neighbourRef, &neighbourTile, &neighbourPoly);

			if (!m_query.filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;

			// get the neighbor node
			rgnGroundQueryNode* neighbourNode = m_nodePool->getNode(neighbourRef, 0);
			if (!neighbourNode)
			{
				m_query.status |= RGN_GROUND_QUERY_OUT_OF_NODES;
				continue;
			}

			// do not expand to nodes that were already visited from the same parent
			if (neighbourNode->pidx != 0 && neighbourNode->pidx == bestNode->pidx)
				continue;

			// If the node is visited the first time, calculate node position.
			if (neighbourNode->flags == 0)
			{
				getEdgeMidPoint(bestRef, bestPoly, bestTile,
								neighbourRef, neighbourPoly, neighbourTile,
								neighbourNode->pos);
			}

			// Calculate cost and heuristic.
			float cost = 0.0F;
			float heuristic = 0.0F;

			// raycast parent
			bool foundShortCut = false;
			rayHit.pathCost = rayHit.t = 0.0F;
			if (tryLOS)
			{
				raycast(parentRef, parentNode->pos, neighbourNode->pos, m_query.filter, RGN_GROUND_QUERY_RAYCAST_USE_COSTS, &rayHit, grandpaRef);
				foundShortCut = rayHit.t >= 1.0f;
			}

			// update move cost
			if (foundShortCut)
			{
				// shortcut found using raycast. Using shorter cost instead
				cost = parentNode->cost + rayHit.pathCost;
			}
			else
			{
				// No shortcut found.
				const float curCost = m_query.filter->getCost(bestNode->pos, neighbourNode->pos,
															  parentRef, parentTile, parentPoly,
															bestRef, bestTile, bestPoly,
															neighbourRef, neighbourTile, neighbourPoly);
				cost = bestNode->cost + curCost;
			}

			// Special case for last node.
			if (neighbourRef == m_query.endRef)
			{
				const float endCost = m_query.filter->getCost(neighbourNode->pos, m_query.endPos,
														  bestRef, bestTile, bestPoly,
														  neighbourRef, neighbourTile, neighbourPoly,
														  0, nullptr, nullptr);

				cost = cost + endCost;
				heuristic = 0.0F;
			}
			else
			{
				heuristic = rgnGroundQueryVdist(neighbourNode->pos, m_query.endPos)*heuristicScale;
			}

			const float total = cost + heuristic;

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;
			// The node is already visited and process, and the new result is worse, skip.
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_CLOSED) && total >= neighbourNode->total)
				continue;

			// Add or update the node.
			neighbourNode->setParentIndex(
				foundShortCut ? bestNode->pidx : m_nodePool->getNodeIdx(bestNode));
			neighbourNode->id = neighbourRef;
			neighbourNode->clearFlags(
				RGN_GROUND_QUERY_NODE_CLOSED | RGN_GROUND_QUERY_NODE_PARENT_DETACHED);
			neighbourNode->cost = cost;
			neighbourNode->total = total;
			if (foundShortCut)
				neighbourNode->addFlags(RGN_GROUND_QUERY_NODE_PARENT_DETACHED);

			if (neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN)
			{
				// Already in open, update node location.
				m_openList->modify(neighbourNode);
			}
			else
			{
				// Put the node in open list.
				neighbourNode->addFlags(RGN_GROUND_QUERY_NODE_OPEN);
				m_openList->push(neighbourNode);
			}

			// Update nearest node to target so far.
			if (heuristic < m_query.lastBestNodeCost)
			{
				m_query.lastBestNodeCost = heuristic;
				m_query.lastBestNode = neighbourNode;
			}
		}
	}

	// Exhausted all nodes, but could not find path.
	if (m_openList->empty())
	{
		const rgnGroundQueryStatus details = m_query.status & RGN_GROUND_QUERY_STATUS_DETAIL_MASK;
		m_query.status = RGN_GROUND_QUERY_SUCCESS | details;
	}

	if (doneIters)
		*doneIters = iter;

	return m_query.status;
}

int rgnGroundQueryNavMeshQuery::storeSlicedPath(rgnGroundQueryNode* endNode, rgnGroundQueryPolyRef* path, const int maxPath)
{
	rgnGroundQueryNode* prev = nullptr;
	rgnGroundQueryNode* node = endNode;
	unsigned int prevRay = 0;
	do
	{
		rgnGroundQueryNode* next = m_nodePool->getNodeAtIdx(node->pidx);
		node->setParentIndex(m_nodePool->getNodeIdx(prev));
		prev = node;
		const unsigned int nextRay = node->flags & RGN_GROUND_QUERY_NODE_PARENT_DETACHED;
		node->clearFlags(RGN_GROUND_QUERY_NODE_PARENT_DETACHED);
		node->addFlags(prevRay);
		prevRay = nextRay;
		node = next;
	}
	while (node);

	int count = 0;
	node = prev;
	do
	{
		rgnGroundQueryNode* next = m_nodePool->getNodeAtIdx(node->pidx);
		rgnGroundQueryStatus status = 0;
		if (node->flags & RGN_GROUND_QUERY_NODE_PARENT_DETACHED)
		{
			float t = 0.0F;
			float normal[3]{};
			int rayCount = 0;
			status = raycast(node->id, node->pos, next->pos, m_query.filter, &t, normal,
						 path + count, &rayCount, maxPath - count);
			count += rayCount;
			if (count > 0 && path[count - 1] == next->id)
				--count;
		}
		else
		{
			path[count++] = node->id;
			if (count >= maxPath)
				status = RGN_GROUND_QUERY_BUFFER_TOO_SMALL;
		}

		if (status & RGN_GROUND_QUERY_STATUS_DETAIL_MASK)
		{
			m_query.status |= status & RGN_GROUND_QUERY_STATUS_DETAIL_MASK;
			break;
		}
		node = next;
	}
	while (node);
	return count;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::finalizeSlicedFindPath(rgnGroundQueryPolyRef* path, int* pathCount, const int maxPath)
{
	if (!pathCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*pathCount = 0;

	if (!path || maxPath <= 0)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	if (rgnGroundQueryStatusFailed(m_query.status))
	{
		// Reset query.
		memset(&m_query, 0, sizeof(rgnGroundQueryQueryData));
		return RGN_GROUND_QUERY_FAILURE;
	}

	int n = 0;

	if (m_query.startRef == m_query.endRef)
	{
		// Special case: the search starts and ends at same poly.
		path[n++] = m_query.startRef;
	}
	else
	{
		rgnGroundQueryAssert(m_query.lastBestNode);

		if (m_query.lastBestNode->id != m_query.endRef)
			m_query.status |= RGN_GROUND_QUERY_PARTIAL_RESULT;
		n = storeSlicedPath(m_query.lastBestNode, path, maxPath);
	}

	const rgnGroundQueryStatus details = m_query.status & RGN_GROUND_QUERY_STATUS_DETAIL_MASK;

	// Reset query.
	memset(&m_query, 0, sizeof(rgnGroundQueryQueryData));

	*pathCount = n;

	return RGN_GROUND_QUERY_SUCCESS | details;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::finalizeSlicedFindPathPartial(const rgnGroundQueryPolyRef* existing, const int existingSize,
													   rgnGroundQueryPolyRef* path, int* pathCount, const int maxPath)
{
	if (!pathCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*pathCount = 0;

	if (!existing || existingSize <= 0 || !path || !pathCount || maxPath <= 0)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	if (rgnGroundQueryStatusFailed(m_query.status))
	{
		// Reset query.
		memset(&m_query, 0, sizeof(rgnGroundQueryQueryData));
		return RGN_GROUND_QUERY_FAILURE;
	}

	int n = 0;

	if (m_query.startRef == m_query.endRef)
	{
		// Special case: the search starts and ends at same poly.
		path[n++] = m_query.startRef;
	}
	else
	{
		// Find furthest existing node that was visited.
		rgnGroundQueryNode* node = nullptr;
		for (int i = existingSize-1; i >= 0; --i)
		{
			m_nodePool->findNodes(existing[i], &node, 1);
			if (node)
				break;
		}

		if (!node)
		{
			m_query.status |= RGN_GROUND_QUERY_PARTIAL_RESULT;
			rgnGroundQueryAssert(m_query.lastBestNode);
			node = m_query.lastBestNode;
		}

		n = storeSlicedPath(node, path, maxPath);
	}

	const rgnGroundQueryStatus details = m_query.status & RGN_GROUND_QUERY_STATUS_DETAIL_MASK;

	// Reset query.
	memset(&m_query, 0, sizeof(rgnGroundQueryQueryData));

	*pathCount = n;

	return RGN_GROUND_QUERY_SUCCESS | details;
}
