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
#include "ground_query_common.h"
#include "ground_query_assertions.h"
#include "ground_query_status.h"

/// @par
///
/// This method is optimized for small delta movement and a small number of
/// polygons. If used for too great a distance, the result set will form an
/// incomplete path.
///
/// @p resultPos will equal the @p endPos if the end is reached.
/// Otherwise the closest reachable position will be returned.
///
/// @p resultPos is not projected onto the surface of the navigation
/// mesh. Use #getPolyHeight if this is needed.
///
/// This method treats the end position in the same manner as
/// the #raycast method. (As a 2D point.) See that method's documentation
/// for details.
///
/// If the @p visited array is too small to hold the entire result set, it will
/// be filled as far as possible from the start position toward the end
/// position.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::moveAlongSurface(rgnGroundQueryPolyRef startRef, const float* startPos, const float* endPos,
										  const rgnGroundQueryQueryFilter* filter,
										  float* resultPos, rgnGroundQueryPolyRef* visited, int* visitedCount, const int maxVisitedSize) const
{
	rgnGroundQueryAssert(m_nav);
	rgnGroundQueryAssert(m_tinyNodePool);

	if (!visitedCount)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	*visitedCount = 0;

	if (!m_nav->isValidPolyRef(startRef) ||
		!startPos || !rgnGroundQueryVisfinite(startPos) ||
		!endPos || !rgnGroundQueryVisfinite(endPos) ||
		!filter || !resultPos || !visited ||
		maxVisitedSize <= 0)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	rgnGroundQueryStatus status = RGN_GROUND_QUERY_SUCCESS;

	static constexpr int MAX_STACK = 48;
	rgnGroundQueryNode* stack[MAX_STACK]{};
	int nstack = 0;

	m_tinyNodePool->clear();

	rgnGroundQueryNode* startNode = m_tinyNodePool->getNode(startRef);
	if (!startNode)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_NODES;
	startNode->setParentIndex(0);
	startNode->cost = 0.0f;
	startNode->total = 0.0f;
	startNode->id = startRef;
	startNode->setFlags(RGN_GROUND_QUERY_NODE_CLOSED);
	stack[nstack++] = startNode;

	float bestPos[3]{};
	float bestDist = FLT_MAX;
	rgnGroundQueryNode* bestNode = nullptr;
	rgnGroundQueryVcopy(bestPos, startPos);

	// Search constraints
	float searchPos[3]{};
	float searchRadSqr = 0.0f;
	rgnGroundQueryVlerp(searchPos, startPos, endPos, 0.5f);
	searchRadSqr = rgnGroundQuerySqr(rgnGroundQueryVdist(startPos, endPos)/2.0f + 0.001f);

	float verts[RGN_GROUND_QUERY_VERTS_PER_POLYGON*3]{};

	while (nstack)
	{
		// Pop front.
		rgnGroundQueryNode* curNode = stack[0];
		for (int i = 0; i < nstack-1; ++i)
			stack[i] = stack[i+1];
		nstack--;

		// Get poly and tile.
		// The API input has been checked already, skip checking internal data.
		const rgnGroundQueryPolyRef curRef = curNode->id;
		const rgnGroundQueryMeshTile* curTile = nullptr;
		const rgnGroundQueryPoly* curPoly = nullptr;
		m_nav->getTileAndPolyByRefUnsafe(curRef, &curTile, &curPoly);

		// Collect vertices.
		const int nverts = curPoly->vertCount;
		for (int i = 0; i < nverts; ++i)
			rgnGroundQueryVcopy(rgnGroundQueryTupleAt(verts, i, 3),
				rgnGroundQueryTupleAt(curTile->verts, curPoly->verts[i], 3));

		// If target is inside the poly, stop search.
		if (rgnGroundQueryPointInPolygon(endPos, verts, nverts))
		{
			bestNode = curNode;
			rgnGroundQueryVcopy(bestPos, endPos);
			break;
		}

		// Find wall edges and find nearest point inside the walls.
		for (int i = 0, j = static_cast<int>(curPoly->vertCount)-1; i < static_cast<int>(curPoly->vertCount); j = i++)
		{
			const bool externalEdge = (curPoly->neis[j] & RGN_GROUND_QUERY_EXT_LINK) != 0;
			// Find links to neighbours.
			static constexpr int MAX_NEIS = 8;
			int nneis = 0;
			rgnGroundQueryPolyRef neis[MAX_NEIS]{};

			if (externalEdge)
			{
				// Tile border.
				for (unsigned int k = curPoly->firstLink; k != RGN_GROUND_QUERY_NULL_LINK; k = curTile->links[k].next)
				{
					const rgnGroundQueryLink* link = &curTile->links[k];
					if (link->edge == j)
					{
						if (link->ref != 0)
						{
							const rgnGroundQueryMeshTile* neiTile = nullptr;
							const rgnGroundQueryPoly* neiPoly = nullptr;
							m_nav->getTileAndPolyByRefUnsafe(link->ref, &neiTile, &neiPoly);
							if (filter->passFilter(link->ref, neiTile, neiPoly))
							{
								if (nneis < MAX_NEIS)
									neis[nneis++] = link->ref;
							}
						}
					}
				}
			}
			else if (curPoly->neis[j])
			{
				const unsigned int idx = static_cast<unsigned int>(curPoly->neis[j]-1);
				const rgnGroundQueryPolyRef ref = m_nav->getPolyRefBase(curTile) | idx;
				if (filter->passFilter(ref, curTile, &curTile->polys[idx]))
				{
					// Internal edge, encode id.
					neis[nneis++] = ref;
				}
			}

			if (!nneis)
			{
				// Wall edge, calc distance.
				const float* vj = rgnGroundQueryTupleAt(verts, j, 3);
				const float* vi = rgnGroundQueryTupleAt(verts, i, 3);
				float tseg = 0.0f;
				const float distSqr = rgnGroundQueryDistancePtSegSqr2D(endPos, vj, vi, tseg);
				if (distSqr < bestDist)
				{
                    // Update nearest distance.
					rgnGroundQueryVlerp(bestPos, vj,vi, tseg);
					bestDist = distSqr;
					bestNode = curNode;
				}
			}
			else
			{
				for (int k = 0; k < nneis; ++k)
				{
					// Skip if no node can be allocated.
					rgnGroundQueryNode* neighbourNode = m_tinyNodePool->getNode(neis[k]);
					if (!neighbourNode)
						continue;
					// Skip if already visited.
					if (neighbourNode->flags & RGN_GROUND_QUERY_NODE_CLOSED)
						continue;

					// Internal neighbours share the complete polygon edge. External links may expose
					// only a clipped tile-border portal, so using the complete edge can admit a
					// disconnected neighbour outside the movement search constraint.
					const float* portalStart = rgnGroundQueryTupleAt(verts, j, 3);
					const float* portalEnd = rgnGroundQueryTupleAt(verts, i, 3);
					float left[3]{};
					float right[3]{};
					if (externalEdge)
					{
						unsigned char fromType = 0;
						unsigned char toType = 0;
						if (rgnGroundQueryStatusFailed(
								getPortalPoints(curRef, neis[k], left, right, fromType, toType)))
							continue;
						portalStart = left;
						portalEnd = right;
					}
					float tseg = 0.0f;
					float distSqr = rgnGroundQueryDistancePtSegSqr2D(
						searchPos, portalStart, portalEnd, tseg);
					if (distSqr > searchRadSqr)
						continue;

					// Mark as the node as visited and push to queue.
					if (nstack < MAX_STACK)
					{
						neighbourNode->setParentIndex(m_tinyNodePool->getNodeIdx(curNode));
						neighbourNode->addFlags(RGN_GROUND_QUERY_NODE_CLOSED);
						stack[nstack++] = neighbourNode;
					}
				}
			}
		}
	}

	int n = 0;
	if (bestNode)
	{
		// Reverse the path.
		rgnGroundQueryNode* prev = nullptr;
		rgnGroundQueryNode* node = bestNode;
		do
		{
			rgnGroundQueryNode* next = m_tinyNodePool->getNodeAtIdx(node->pidx);
			node->setParentIndex(m_tinyNodePool->getNodeIdx(prev));
			prev = node;
			node = next;
		}
		while (node);

		// Store result
		node = prev;
		do
		{
			visited[n++] = node->id;
			if (n >= maxVisitedSize)
			{
				status |= RGN_GROUND_QUERY_BUFFER_TOO_SMALL;
				break;
			}
			node = m_tinyNodePool->getNodeAtIdx(node->pidx);
		}
		while (node);
	}

	rgnGroundQueryVcopy(resultPos, bestPos);

	*visitedCount = n;

	return status;
}


rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getPortalPoints(rgnGroundQueryPolyRef from, rgnGroundQueryPolyRef to, float* left, float* right,
										 unsigned char& fromType, unsigned char& toType) const
{
	rgnGroundQueryAssert(m_nav);

	const rgnGroundQueryMeshTile* fromTile = nullptr;
	const rgnGroundQueryPoly* fromPoly = nullptr;
	if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(from, &fromTile, &fromPoly)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	fromType = fromPoly->getType();

	const rgnGroundQueryMeshTile* toTile = nullptr;
	const rgnGroundQueryPoly* toPoly = nullptr;
	if (rgnGroundQueryStatusFailed(m_nav->getTileAndPolyByRef(to, &toTile, &toPoly)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	toType = toPoly->getType();

	return getPortalPoints(from, fromPoly, fromTile, to, toPoly, toTile, left, right);
}

// Returns portal points between two polygons.
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getPortalPoints(rgnGroundQueryPolyRef from, const rgnGroundQueryPoly* fromPoly, const rgnGroundQueryMeshTile* fromTile,
										 rgnGroundQueryPolyRef to, const rgnGroundQueryPoly* toPoly, const rgnGroundQueryMeshTile* toTile,
										 float* left, float* right) const
{
	// Find the link that points to the 'to' polygon.
	const rgnGroundQueryLink* link = nullptr;
	for (unsigned int i = fromPoly->firstLink; i != RGN_GROUND_QUERY_NULL_LINK; i = fromTile->links[i].next)
	{
		if (fromTile->links[i].ref == to)
		{
			link = &fromTile->links[i];
			break;
		}
	}
	if (!link)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// Handle off-mesh connections.
	if (fromPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
	{
		// Find link that points to first vertex.
		for (unsigned int i = fromPoly->firstLink; i != RGN_GROUND_QUERY_NULL_LINK; i = fromTile->links[i].next)
		{
			if (fromTile->links[i].ref == to)
			{
				const int v = fromTile->links[i].edge;
				const float* vertex = rgnGroundQueryTupleAt(fromTile->verts, fromPoly->verts[v], 3);
				rgnGroundQueryVcopy(left, vertex);
				rgnGroundQueryVcopy(right, vertex);
				return RGN_GROUND_QUERY_SUCCESS;
			}
		}
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	if (toPoly->getType() == RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
	{
		for (unsigned int i = toPoly->firstLink; i != RGN_GROUND_QUERY_NULL_LINK; i = toTile->links[i].next)
		{
			if (toTile->links[i].ref == from)
			{
				const int v = toTile->links[i].edge;
				const float* vertex = rgnGroundQueryTupleAt(toTile->verts, toPoly->verts[v], 3);
				rgnGroundQueryVcopy(left, vertex);
				rgnGroundQueryVcopy(right, vertex);
				return RGN_GROUND_QUERY_SUCCESS;
			}
		}
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	// Find portal vertices.
	const int v0 = fromPoly->verts[link->edge];
	const int v1 = fromPoly->verts[(link->edge+1) % static_cast<int>(fromPoly->vertCount)];
	const float* portalStart = rgnGroundQueryTupleAt(fromTile->verts, v0, 3);
	const float* portalEnd = rgnGroundQueryTupleAt(fromTile->verts, v1, 3);
	rgnGroundQueryVcopy(left, portalStart);
	rgnGroundQueryVcopy(right, portalEnd);

	// If the link is at tile boundary, rgnGroundQueryClamp the vertices to
	// the link width.
	if (link->side != 0xff)
	{
		// Unpack portal limits.
		if (link->bmin != 0 || link->bmax != 255)
		{
			const float s = 1.0f/255.0f;
			const float tmin = static_cast<float>(link->bmin)*s;
			const float tmax = static_cast<float>(link->bmax)*s;
			rgnGroundQueryVlerp(left, portalStart, portalEnd, tmin);
			rgnGroundQueryVlerp(right, portalStart, portalEnd, tmax);
		}
	}

	return RGN_GROUND_QUERY_SUCCESS;
}

// Returns edge mid point between two polygons.
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getEdgeMidPoint(rgnGroundQueryPolyRef from, rgnGroundQueryPolyRef to, float* mid) const
{
	float left[3]{};
	float right[3]{};
	unsigned char fromType = 0;
	unsigned char toType = 0;
	if (rgnGroundQueryStatusFailed(getPortalPoints(from, to, left,right, fromType, toType)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	mid[0] = (left[0]+right[0])*0.5f;
	mid[1] = (left[1]+right[1])*0.5f;
	mid[2] = (left[2]+right[2])*0.5f;
	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::getEdgeMidPoint(rgnGroundQueryPolyRef from, const rgnGroundQueryPoly* fromPoly, const rgnGroundQueryMeshTile* fromTile,
										 rgnGroundQueryPolyRef to, const rgnGroundQueryPoly* toPoly, const rgnGroundQueryMeshTile* toTile,
										 float* mid) const
{
	float left[3]{};
	float right[3]{};
	if (rgnGroundQueryStatusFailed(getPortalPoints(from, fromPoly, fromTile, to, toPoly, toTile, left, right)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	mid[0] = (left[0]+right[0])*0.5f;
	mid[1] = (left[1]+right[1])*0.5f;
	mid[2] = (left[2]+right[2])*0.5f;
	return RGN_GROUND_QUERY_SUCCESS;
}
