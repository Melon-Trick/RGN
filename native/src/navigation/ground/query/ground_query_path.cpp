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
#include <cmath>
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
/// If the end polygon cannot be reached through the navigation graph,
/// the last polygon in the path will be the nearest the end polygon.
///
/// If the path array is to small to hold the full result, it will be filled as
/// far as possible from the start polygon toward the end polygon.
///
/// The start and end positions are used to calculate traversal costs.
/// (The y-values impact the result.)
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::findPath(rgnGroundQueryPolyRef startRef, rgnGroundQueryPolyRef endRef,
								  const float* startPos, const float* endPos,
								  const rgnGroundQueryQueryFilter* filter,
								  rgnGroundQueryPolyRef* path, int* pathCount, const int maxPath,
                                  unsigned int* expandedCount) const
{
    unsigned int interruptionCounter = 0;
    // Export existing kernel work once on every return, including interruption
    // and refusal. No per-node telemetry or allocation is introduced.
    struct WorkOutput {
        unsigned int* output;
        const unsigned int& value;
        WorkOutput(unsigned int* destination, const unsigned int& counter) noexcept
            : output(destination), value(counter) {}
        WorkOutput(const WorkOutput&) = delete;
        WorkOutput& operator=(const WorkOutput&) = delete;
        WorkOutput(WorkOutput&&) = delete;
        WorkOutput& operator=(WorkOutput&&) = delete;
        ~WorkOutput() { if (output) *output = value; }
    } workOutput{expandedCount, interruptionCounter};
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_nodePool);
	rgnGroundQueryAssert(m_openList);

	if (!pathCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*pathCount = 0;

	// Validate input
	if (!m_nav->isValidPolyRef(startRef) || !m_nav->isValidPolyRef(endRef) ||
		!startPos || !rgnGroundQueryVisfinite(startPos) ||
		!endPos || !rgnGroundQueryVisfinite(endPos) ||
		!filter || !path || maxPath <= 0)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	// A same-polygon query must not expose the previous search's costs or closed nodes.
	m_nodePool->clear();
	m_openList->clear();

	if (startRef == endRef)
	{
		path[0] = startRef;
		*pathCount = 1;
		return RGN_GROUND_QUERY_SUCCESS;
	}

	rgnGroundQueryNode* startNode = m_nodePool->getNode(startRef);
	if (!startNode)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_NODES;

	rgnGroundQueryVcopy(startNode->pos, startPos);
	startNode->setParentIndex(0);
	startNode->cost = 0.0F;
	startNode->total = filter->uniformCost() ? 0.F : filter->heuristic(startPos, endPos, rgnGroundQueryVdist(startPos, endPos) * heuristicScale);
	if (!std::isfinite(startNode->total)) return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	startNode->id = startRef;
	startNode->setFlags(RGN_GROUND_QUERY_NODE_OPEN);
	m_openList->push(startNode);

	rgnGroundQueryNode* lastBestNode = startNode;
	float lastBestNodeCost = startNode->total;

	bool outOfNodes = false;

	while (!m_openList->empty())
	{
		if (interruptionCounter >= filter->maximumExpandedNodes())
		{
			outOfNodes = true;
			break;
		}
		// Keep the hot loop cheap while bounding cancellation/deadline latency.
		if ((interruptionCounter++ & 63u) == 0u && filter->shouldAbort())
			return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_QUERY_ABORTED;

		// Remove node from open list and put it in closed list.
		rgnGroundQueryNode* bestNode = m_openList->pop();
		bestNode->clearFlags(RGN_GROUND_QUERY_NODE_OPEN);
		bestNode->addFlags(RGN_GROUND_QUERY_NODE_CLOSED);

		// Reached the goal, stop searching.
		if (bestNode->id == endRef)
		{
			lastBestNode = bestNode;
			break;
		}

		// Get current poly and tile.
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

			if (!filter->passFilter(neighbourRef, neighbourTile, neighbourPoly))
				continue;

			// deal explicitly with crossing tile boundaries
			unsigned char crossSide = 0;
			if (bestTile->links[i].side != 0xff)
				crossSide = static_cast<unsigned char>(static_cast<unsigned int>(bestTile->links[i].side) >> 1U);

			// get the node
			rgnGroundQueryNode* neighbourNode = m_nodePool->getNode(neighbourRef, crossSide);
			if (!neighbourNode)
			{
				outOfNodes = true;
				continue;
			}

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

			// Special case for last node.
			if (neighbourRef == endRef)
			{
				// Cost
				const float curCost = filter->getCost(bestNode->pos, neighbourNode->pos,
													  parentRef, parentTile, parentPoly,
													  bestRef, bestTile, bestPoly,
													  neighbourRef, neighbourTile, neighbourPoly);
				const float endCost = filter->getCost(neighbourNode->pos, endPos,
												  bestRef, bestTile, bestPoly,
												  neighbourRef, neighbourTile, neighbourPoly,
												  0, nullptr, nullptr);

				cost = bestNode->cost + curCost + endCost;
				heuristic = 0.0F;
			}
			else
			{
				// Cost
				const float curCost = filter->getCost(bestNode->pos, neighbourNode->pos,
													  parentRef, parentTile, parentPoly,
													  bestRef, bestTile, bestPoly,
													  neighbourRef, neighbourTile, neighbourPoly);
				cost = bestNode->cost + curCost;
				heuristic = rgnGroundQueryVdist(neighbourNode->pos, endPos)*heuristicScale;
			}

			if (!std::isfinite(cost)) continue;
			// The terminal segment is already charged above; no remaining cost is estimated.
            const float adjustedHeuristic = filter->uniformCost() || neighbourRef == endRef ? 0.F : filter->heuristic(neighbourNode->pos, endPos, heuristic);
			if (!std::isfinite(adjustedHeuristic)) continue;
			const float total = cost + adjustedHeuristic;

			// The node is already in open list and the new result is worse, skip.
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_OPEN) && total >= neighbourNode->total)
				continue;
			// The node is already visited and process, and the new result is worse, skip.
			if ((neighbourNode->flags & RGN_GROUND_QUERY_NODE_CLOSED) && total >= neighbourNode->total)
				continue;

			// Add or update the node.
			neighbourNode->setParentIndex(m_nodePool->getNodeIdx(bestNode));
			neighbourNode->id = neighbourRef;
			neighbourNode->clearFlags(RGN_GROUND_QUERY_NODE_CLOSED);
			neighbourNode->cost = cost;
			neighbourNode->total = total;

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
			if (heuristic < lastBestNodeCost)
			{
				lastBestNodeCost = heuristic;
				lastBestNode = neighbourNode;
			}
		}
	}

	rgnGroundQueryStatus status = getPathToNode(lastBestNode, path, pathCount, maxPath);

	if (lastBestNode->id != endRef)
		status |= RGN_GROUND_QUERY_PARTIAL_RESULT;

	if (outOfNodes)
		status |= RGN_GROUND_QUERY_OUT_OF_NODES;

	return status;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getPathToNode(rgnGroundQueryNode* endNode, rgnGroundQueryPolyRef* path, int* pathCount, int maxPath) const
{
	// Find the length of the entire path.
	rgnGroundQueryNode* curNode = endNode;
	int length = 0;
	do
	{
		length++;
		curNode = m_nodePool->getNodeAtIdx(curNode->pidx);
	} while (curNode);

	// If the path cannot be fully stored then advance to the last node we will be able to store.
	curNode = endNode;
	int writeCount = length;
	for (; writeCount > maxPath; writeCount--)
	{
		rgnGroundQueryAssert(curNode);

		curNode = m_nodePool->getNodeAtIdx(curNode->pidx);
	}

	// Write path
	for (int i = writeCount - 1; i >= 0; i--)
	{
		rgnGroundQueryAssert(curNode);

		path[i] = curNode->id;
		curNode = m_nodePool->getNodeAtIdx(curNode->pidx);
	}

	rgnGroundQueryAssert(!curNode);

	*pathCount = rgnGroundQueryMin(length, maxPath);

	if (length > maxPath)
		return RGN_GROUND_QUERY_SUCCESS | RGN_GROUND_QUERY_BUFFER_TOO_SMALL;

	return RGN_GROUND_QUERY_SUCCESS;
}
