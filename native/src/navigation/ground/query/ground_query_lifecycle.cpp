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

/// @class btsGroundQueryQueryFilter
///
/// <b>The Default Implementation</b>
///
/// At construction: All area costs default to 1.0.  All flags are included
/// and none are excluded.
///
/// If a polygon has both an include and an exclude flag, it will be excluded.
///
/// The way filtering works, a navigation mesh polygon must have at least one flag
/// set to ever be considered by a query. So a polygon with no flags will never
/// be considered.
///
/// Setting the include flags to 0 will result in all polygons being excluded.
///
/// <b>Custom Implementations</b>
///
/// BTS_GROUND_QUERY_VIRTUAL_QUERYFILTER must be defined in order to extend this class.
///
/// Implement a custom query filter by overriding the virtual passFilter()
/// and getCost() functions. If this is done, both functions should be as
/// fast as possible. Use cached local copies of data rather than accessing
/// your own objects where possible.
///
/// Custom implementations do not need to adhere to the flags or cost logic
/// used by the default implementation.
///
/// In order for A* searches to work properly, the cost should be proportional to
/// the travel distance. Implementing a cost modifier less than 1.0 is likely
/// to lead to problems during pathfinding.
///
/// @see btsGroundQueryNavMeshQuery

btsGroundQueryQueryFilter::btsGroundQueryQueryFilter() :
	m_includeFlags(0xffff),
	m_excludeFlags(0),
	m_abortCallback(0),
	m_abortContext(0)
{
	for (int i = 0; i < BTS_GROUND_QUERY_MAX_AREAS; ++i)
		m_areaCost[i] = 1.0f;
}

#ifdef BTS_GROUND_QUERY_VIRTUAL_QUERYFILTER
bool btsGroundQueryQueryFilter::passFilter(const btsGroundQueryPolyRef /*ref*/,
							   const btsGroundQueryMeshTile* /*tile*/,
							   const btsGroundQueryPoly* poly) const
{
	return (poly->flags & m_includeFlags) != 0 && (poly->flags & m_excludeFlags) == 0;
}

float btsGroundQueryQueryFilter::getCost(const float* pa, const float* pb,
							 const btsGroundQueryPolyRef /*prevRef*/, const btsGroundQueryMeshTile* /*prevTile*/, const btsGroundQueryPoly* /*prevPoly*/,
							 const btsGroundQueryPolyRef /*curRef*/, const btsGroundQueryMeshTile* /*curTile*/, const btsGroundQueryPoly* curPoly,
							 const btsGroundQueryPolyRef /*nextRef*/, const btsGroundQueryMeshTile* /*nextTile*/, const btsGroundQueryPoly* /*nextPoly*/) const
{
	return btsGroundQueryVdist(pa, pb) * m_areaCost[curPoly->getArea()];
}
#else
bool btsGroundQueryQueryFilter::passFilter(const btsGroundQueryPolyRef /*ref*/,
									  const btsGroundQueryMeshTile* /*tile*/,
									  const btsGroundQueryPoly* poly) const
{
	return (poly->flags & m_includeFlags) != 0 && (poly->flags & m_excludeFlags) == 0;
}

float btsGroundQueryQueryFilter::getCost(const float* pa, const float* pb,
									const btsGroundQueryPolyRef /*prevRef*/, const btsGroundQueryMeshTile* /*prevTile*/, const btsGroundQueryPoly* /*prevPoly*/,
									const btsGroundQueryPolyRef /*curRef*/, const btsGroundQueryMeshTile* /*curTile*/, const btsGroundQueryPoly* curPoly,
									const btsGroundQueryPolyRef /*nextRef*/, const btsGroundQueryMeshTile* /*nextTile*/, const btsGroundQueryPoly* /*nextPoly*/) const
{
	return btsGroundQueryVdist(pa, pb) * m_areaCost[curPoly->getArea()];
}
#endif



btsGroundQueryNavMeshQuery* btsGroundQueryAllocNavMeshQuery()
{
	void* mem = btsGroundQueryAlloc(sizeof(btsGroundQueryNavMeshQuery), BTS_GROUND_QUERY_ALLOC_PERM);
	if (!mem) return 0;
	return new(mem) btsGroundQueryNavMeshQuery;
}

void btsGroundQueryFreeNavMeshQuery(btsGroundQueryNavMeshQuery* navmesh)
{
	if (!navmesh) return;
	navmesh->~btsGroundQueryNavMeshQuery();
	btsGroundQueryFree(navmesh);
}

btsGroundQueryPolyQuery::~btsGroundQueryPolyQuery()
{
	// Defined out of line to fix the weak v-tables warning
}

//////////////////////////////////////////////////////////////////////////////////////////

/// @class btsGroundQueryNavMeshQuery
///
/// For methods that support undersized buffers, if the buffer is too small
/// to hold the entire result set the return status of the method will include
/// the #BTS_GROUND_QUERY_BUFFER_TOO_SMALL flag.
///
/// Constant member functions can be used by multiple clients without side
/// effects. (E.g. No change to the closed list. No impact on an in-progress
/// sliced path query. Etc.)
///
/// Walls and portals: A @e wall is a polygon segment that is
/// considered impassable. A @e portal is a passable segment between polygons.
/// A portal may be treated as a wall based on the btsGroundQueryQueryFilter used for a query.
///
/// @see btsGroundQueryNavMesh, btsGroundQueryQueryFilter, #btsGroundQueryAllocNavMeshQuery(), #btsGroundQueryAllocNavMeshQuery()

btsGroundQueryNavMeshQuery::btsGroundQueryNavMeshQuery() :
	m_nav(0),
	m_tinyNodePool(0),
	m_nodePool(0),
	m_openList(0)
{
	memset(&m_query, 0, sizeof(btsGroundQueryQueryData));
}

btsGroundQueryNavMeshQuery::~btsGroundQueryNavMeshQuery()
{
	if (m_tinyNodePool)
		m_tinyNodePool->~btsGroundQueryNodePool();
	if (m_nodePool)
		m_nodePool->~btsGroundQueryNodePool();
	if (m_openList)
		m_openList->~btsGroundQueryNodeQueue();
	btsGroundQueryFree(m_tinyNodePool);
	btsGroundQueryFree(m_nodePool);
	btsGroundQueryFree(m_openList);
}

/// @par
///
/// Must be the first function called after construction, before other
/// functions are used.
///
/// This function can be used multiple times.
btsGroundQueryStatus btsGroundQueryNavMeshQuery::init(const btsGroundQueryNavMesh* nav, const int maxNodes)
{
	if (maxNodes > BTS_GROUND_QUERY_NULL_IDX || maxNodes > (1 << BTS_GROUND_QUERY_NODE_PARENT_BITS) - 1)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	m_nav = nav;

	if (!m_nodePool || m_nodePool->getMaxNodes() < maxNodes)
	{
		if (m_nodePool)
		{
			m_nodePool->~btsGroundQueryNodePool();
			btsGroundQueryFree(m_nodePool);
			m_nodePool = 0;
		}
		m_nodePool = new (btsGroundQueryAlloc(sizeof(btsGroundQueryNodePool), BTS_GROUND_QUERY_ALLOC_PERM)) btsGroundQueryNodePool(maxNodes, btsGroundQueryNextPow2(maxNodes/4));
		if (!m_nodePool)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	}
	else
	{
		m_nodePool->clear();
	}

	if (!m_tinyNodePool)
	{
		m_tinyNodePool = new (btsGroundQueryAlloc(sizeof(btsGroundQueryNodePool), BTS_GROUND_QUERY_ALLOC_PERM)) btsGroundQueryNodePool(64, 32);
		if (!m_tinyNodePool)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	}
	else
	{
		m_tinyNodePool->clear();
	}

	if (!m_openList || m_openList->getCapacity() < maxNodes)
	{
		if (m_openList)
		{
			m_openList->~btsGroundQueryNodeQueue();
			btsGroundQueryFree(m_openList);
			m_openList = 0;
		}
		m_openList = new (btsGroundQueryAlloc(sizeof(btsGroundQueryNodeQueue), BTS_GROUND_QUERY_ALLOC_PERM)) btsGroundQueryNodeQueue(maxNodes);
		if (!m_openList)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	}
	else
	{
		m_openList->clear();
	}

	return BTS_GROUND_QUERY_SUCCESS;
}
