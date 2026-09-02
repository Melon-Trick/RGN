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

void btsGroundQueryNavMeshQuery::queryPolygonsInTile(const btsGroundQueryMeshTile* tile, const float* qmin, const float* qmax,
										 const btsGroundQueryQueryFilter* filter, btsGroundQueryPolyQuery* query) const
{
	btsGroundQueryAssert(m_nav);
	static const int batchSize = 32;
	btsGroundQueryPolyRef polyRefs[batchSize];
	btsGroundQueryPoly* polys[batchSize];
	int n = 0;

	if (tile->bvTree)
	{
		const btsGroundQueryBVNode* node = &tile->bvTree[0];
		const btsGroundQueryBVNode* end = &tile->bvTree[tile->header->bvNodeCount];
		const float* tbmin = tile->header->bmin;
		const float* tbmax = tile->header->bmax;
		const float qfac = tile->header->bvQuantFactor;

		// Calculate quantized box
		unsigned short bmin[3], bmax[3];
		// btsGroundQueryClamp query box to world box.
		float minx = btsGroundQueryClamp(qmin[0], tbmin[0], tbmax[0]) - tbmin[0];
		float miny = btsGroundQueryClamp(qmin[1], tbmin[1], tbmax[1]) - tbmin[1];
		float minz = btsGroundQueryClamp(qmin[2], tbmin[2], tbmax[2]) - tbmin[2];
		float maxx = btsGroundQueryClamp(qmax[0], tbmin[0], tbmax[0]) - tbmin[0];
		float maxy = btsGroundQueryClamp(qmax[1], tbmin[1], tbmax[1]) - tbmin[1];
		float maxz = btsGroundQueryClamp(qmax[2], tbmin[2], tbmax[2]) - tbmin[2];
		// Quantize
		bmin[0] = static_cast<unsigned short>(qfac * minx) & 0xfffe;
		bmin[1] = static_cast<unsigned short>(qfac * miny) & 0xfffe;
		bmin[2] = static_cast<unsigned short>(qfac * minz) & 0xfffe;
		bmax[0] = static_cast<unsigned short>(qfac * maxx + 1) | 1;
		bmax[1] = static_cast<unsigned short>(qfac * maxy + 1) | 1;
		bmax[2] = static_cast<unsigned short>(qfac * maxz + 1) | 1;

		// Traverse tree
		const btsGroundQueryPolyRef base = m_nav->getPolyRefBase(tile);
		while (node < end)
		{
			const bool overlap = btsGroundQueryOverlapQuantBounds(bmin, bmax, node->bmin, node->bmax);
			const bool isLeafNode = node->i >= 0;

			if (isLeafNode && overlap)
			{
				btsGroundQueryPolyRef ref = base | static_cast<btsGroundQueryPolyRef>(node->i);
				if (filter->passFilter(ref, tile, &tile->polys[node->i]))
				{
					polyRefs[n] = ref;
					polys[n] = &tile->polys[node->i];

					if (n == batchSize - 1)
					{
						query->process(tile, polys, polyRefs, batchSize);
						n = 0;
					}
					else
					{
						n++;
					}
				}
			}

			if (overlap || isLeafNode)
				node++;
			else
			{
				const int escapeIndex = -node->i;
				node += escapeIndex;
			}
		}
	}
	else
	{
		float bmin[3], bmax[3];
		const btsGroundQueryPolyRef base = m_nav->getPolyRefBase(tile);
		for (int i = 0; i < tile->header->polyCount; ++i)
		{
			btsGroundQueryPoly* p = &tile->polys[i];
			// Do not return off-mesh connection polygons.
			if (p->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
				continue;
			// Must pass filter
			const btsGroundQueryPolyRef ref = base | static_cast<btsGroundQueryPolyRef>(i);
			if (!filter->passFilter(ref, tile, p))
				continue;
			// Calc polygon bounds.
			const float* v = &tile->verts[p->verts[0]*3];
			btsGroundQueryVcopy(bmin, v);
			btsGroundQueryVcopy(bmax, v);
			for (int j = 1; j < p->vertCount; ++j)
			{
				v = &tile->verts[p->verts[j]*3];
				btsGroundQueryVmin(bmin, v);
				btsGroundQueryVmax(bmax, v);
			}
			if (btsGroundQueryOverlapBounds(qmin, qmax, bmin, bmax))
			{
				polyRefs[n] = ref;
				polys[n] = p;

				if (n == batchSize - 1)
				{
					query->process(tile, polys, polyRefs, batchSize);
					n = 0;
				}
				else
				{
					n++;
				}
			}
		}
	}

	// Process the last polygons that didn't make a full batch.
	if (n > 0)
		query->process(tile, polys, polyRefs, n);
}

class btsGroundQueryCollectPolysQuery : public btsGroundQueryPolyQuery
{
	btsGroundQueryPolyRef* m_polys;
	const int m_maxPolys;
	int m_numCollected;
	bool m_overflow;

public:
	btsGroundQueryCollectPolysQuery(btsGroundQueryPolyRef* polys, const int maxPolys)
		: m_polys(polys), m_maxPolys(maxPolys), m_numCollected(0), m_overflow(false)
	{
	}

	virtual ~btsGroundQueryCollectPolysQuery();

	int numCollected() const { return m_numCollected; }
	bool overflowed() const { return m_overflow; }

	void process(const btsGroundQueryMeshTile* tile, btsGroundQueryPoly** polys, btsGroundQueryPolyRef* refs, int count)
	{
		btsGroundQueryIgnoreUnused(tile);
		btsGroundQueryIgnoreUnused(polys);

		int numLeft = m_maxPolys - m_numCollected;
		int toCopy = count;
		if (toCopy > numLeft)
		{
			m_overflow = true;
			toCopy = numLeft;
		}

		memcpy(m_polys + m_numCollected, refs, static_cast<size_t>(toCopy) * sizeof(btsGroundQueryPolyRef));
		m_numCollected += toCopy;
	}
};

btsGroundQueryCollectPolysQuery::~btsGroundQueryCollectPolysQuery()
{
	// Defined out of line to fix the weak v-tables warning
}

/// @par
///
/// If no polygons are found, the function will return #BTS_GROUND_QUERY_SUCCESS with a
/// @p polyCount of zero.
///
/// If @p polys is too small to hold the entire result set, then the array will
/// be filled to capacity. The method of choosing which polygons from the
/// full set are included in the partial result set is undefined.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::queryPolygons(const float* center, const float* halfExtents,
									   const btsGroundQueryQueryFilter* filter,
									   btsGroundQueryPolyRef* polys, int* polyCount, const int maxPolys) const
{
	if (!polys || !polyCount || maxPolys < 0)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	btsGroundQueryCollectPolysQuery collector(polys, maxPolys);

	btsGroundQueryStatus status = queryPolygons(center, halfExtents, filter, &collector);
	if (btsGroundQueryStatusFailed(status))
		return status;

	*polyCount = collector.numCollected();
	return collector.overflowed() ? BTS_GROUND_QUERY_SUCCESS | BTS_GROUND_QUERY_BUFFER_TOO_SMALL : BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// The query will be invoked with batches of polygons. Polygons passed
/// to the query have bounding boxes that overlap with the center and halfExtents
/// passed to this function. The btsGroundQueryPolyQuery::process function is invoked multiple
/// times until all overlapping polygons have been processed.
///
btsGroundQueryStatus btsGroundQueryNavMeshQuery::queryPolygons(const float* center, const float* halfExtents,
									   const btsGroundQueryQueryFilter* filter, btsGroundQueryPolyQuery* query) const
{
	btsGroundQueryAssert(m_nav);

	if (!center || !btsGroundQueryVisfinite(center) ||
		!halfExtents || !btsGroundQueryVisfinite(halfExtents) ||
		!filter || !query)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	float bmin[3], bmax[3];
	btsGroundQueryVsub(bmin, center, halfExtents);
	btsGroundQueryVadd(bmax, center, halfExtents);

	// Find tiles the query touches.
	int minx, miny, maxx, maxy;
	m_nav->calcTileLoc(bmin, &minx, &miny);
	m_nav->calcTileLoc(bmax, &maxx, &maxy);

	static const int MAX_NEIS = 32;
	const btsGroundQueryMeshTile* neis[MAX_NEIS];

	for (int y = miny; y <= maxy; ++y)
	{
		for (int x = minx; x <= maxx; ++x)
		{
			const int nneis = m_nav->getTilesAt(x,y,neis,MAX_NEIS);
			for (int j = 0; j < nneis; ++j)
			{
				queryPolygonsInTile(neis[j], bmin, bmax, filter, query);
			}
		}
	}

	return BTS_GROUND_QUERY_SUCCESS;
}
