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
#include <cstddef>
#include <new> // IWYU pragma: keep -- required for placement new.
#include <float.h>
#include <utility>

#include "ground_query.h"
#include "ground_query_allocation.h"
#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include "ground_query_node.h"
#include "ground_query_status.h"

namespace
{
template<class T, class... Args>
T* allocateQueryState(Args&&... args)
{
	void* storage = btsGroundQueryAlloc(sizeof(T), BTS_GROUND_QUERY_ALLOC_PERM);
	if (!storage)
		return nullptr;
	T* object = new (storage) T(std::forward<Args>(args)...);
	if (object->valid())
		return object;
	object->~T();
	btsGroundQueryFree(storage);
	return nullptr;
}

template<class T>
void destroyQueryState(T*& object)
{
	if (!object)
		return;
	object->~T();
	btsGroundQueryFree(static_cast<void*>(object));
	object = nullptr;
}
}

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
	m_abortCallback(nullptr),
	m_abortContext(nullptr)
{
	for (float& areaCost : m_areaCost)
		areaCost = 1.0f;
}

bool btsGroundQueryQueryFilter::passFilter(const btsGroundQueryPolyRef /*ref*/,
							   const btsGroundQueryMeshTile* /*tile*/,
							   const btsGroundQueryPoly* poly) const
{
	return (poly->flags & m_includeFlags) != 0 && (poly->flags & m_excludeFlags) == 0;
}

float btsGroundQueryQueryFilter::getCost(const float* pa, const float* pb,
							 const btsGroundQueryPolyRef /*prevRef*/, const btsGroundQueryMeshTile* /*prevTile*/, const btsGroundQueryPoly* /*prevPoly*/,
							 const btsGroundQueryPolyRef curRef, const btsGroundQueryMeshTile* /*curTile*/, const btsGroundQueryPoly* curPoly,
							 const btsGroundQueryPolyRef /*nextRef*/, const btsGroundQueryMeshTile* /*nextTile*/, const btsGroundQueryPoly* /*nextPoly*/) const
{
	const float base = btsGroundQueryVdist(pa, pb) * m_areaCost[curPoly->getArea()];
    return m_costCallback ? m_costCallback(m_costContext, pa, pb, curRef, curPoly, base) : base;
}



btsGroundQueryNavMeshQuery* btsGroundQueryAllocNavMeshQuery()
{
	void* mem = btsGroundQueryAlloc(sizeof(btsGroundQueryNavMeshQuery), BTS_GROUND_QUERY_ALLOC_PERM);
	if (!mem) return nullptr;
	return new(mem) btsGroundQueryNavMeshQuery;
}

void btsGroundQueryFreeNavMeshQuery(btsGroundQueryNavMeshQuery* query)
{
	if (!query) return;
	query->~btsGroundQueryNavMeshQuery();
	btsGroundQueryFree(query);
}

btsGroundQueryPolyQuery::~btsGroundQueryPolyQuery() = default;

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
	m_nav(nullptr),
	m_query{},
	m_tinyNodePool(nullptr),
	m_nodePool(nullptr),
	m_openList(nullptr)
{
}

btsGroundQueryNavMeshQuery::~btsGroundQueryNavMeshQuery()
{
	destroyQueryState(m_tinyNodePool);
	destroyQueryState(m_nodePool);
	destroyQueryState(m_openList);
}

std::size_t btsGroundQueryNavMeshQuery::retainedBytes() const noexcept
{
    return sizeof(*this)
        + (m_tinyNodePool ? static_cast<std::size_t>(m_tinyNodePool->getMemUsed()) : 0)
        + (m_nodePool ? static_cast<std::size_t>(m_nodePool->getMemUsed()) : 0)
        + (m_openList ? static_cast<std::size_t>(m_openList->getMemUsed()) : 0);
}

/// @par
///
/// Must be the first function called after construction, before other
/// functions are used.
///
/// This function can be used multiple times.
btsGroundQueryStatus btsGroundQueryNavMeshQuery::init(const btsGroundQueryNavMesh* nav, const int maxNodes)
{
	if (!nav || maxNodes <= 0 || maxNodes > BTS_GROUND_QUERY_NULL_IDX
		|| static_cast<unsigned int>(maxNodes) > (1U << static_cast<unsigned int>(BTS_GROUND_QUERY_NODE_PARENT_BITS)) - 1U)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	btsGroundQueryNodePool* replacementNodePool = nullptr;
	btsGroundQueryNodePool* replacementTinyNodePool = nullptr;
	btsGroundQueryNodeQueue* replacementOpenList = nullptr;
	const bool needsNodePool = !m_nodePool || m_nodePool->getMaxNodes() < maxNodes;
	const bool needsTinyNodePool = !m_tinyNodePool;
	const bool needsOpenList = !m_openList || m_openList->getCapacity() < maxNodes;
	if (needsNodePool)
	{
		const unsigned int bucketBase = static_cast<unsigned int>(maxNodes) / 4u;
		const unsigned int bucketCount = btsGroundQueryNextPow2(bucketBase > 0u ? bucketBase : 1u);
		replacementNodePool = allocateQueryState<btsGroundQueryNodePool>(
			maxNodes, static_cast<int>(bucketCount));
	}
	if (needsTinyNodePool)
		replacementTinyNodePool = allocateQueryState<btsGroundQueryNodePool>(64, 32);
	if (needsOpenList)
		replacementOpenList = allocateQueryState<btsGroundQueryNodeQueue>(maxNodes);

	if ((needsNodePool && !replacementNodePool)
		|| (needsTinyNodePool && !replacementTinyNodePool)
		|| (needsOpenList && !replacementOpenList))
	{
		destroyQueryState(replacementNodePool);
		destroyQueryState(replacementTinyNodePool);
		destroyQueryState(replacementOpenList);
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	}

	if (replacementNodePool)
	{
		destroyQueryState(m_nodePool);
		m_nodePool = replacementNodePool;
	}
	if (replacementTinyNodePool)
	{
		destroyQueryState(m_tinyNodePool);
		m_tinyNodePool = replacementTinyNodePool;
	}
	if (replacementOpenList)
	{
		destroyQueryState(m_openList);
		m_openList = replacementOpenList;
	}

	m_nodePool->clear();
	m_tinyNodePool->clear();
	m_openList->clear();
	m_nav = nav;

	return BTS_GROUND_QUERY_SUCCESS;
}
