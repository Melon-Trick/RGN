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
#include <cstring>

#include "ground_query.h"
#include "ground_query_mesh.h"
#include "ground_query_assertions.h"
#include "ground_query_common.h"
#include "ground_query_status.h"
#include "ground_query_tile_polygons.h"

void rgnGroundQueryNavMeshQuery::queryPolygonsInTile(const rgnGroundQueryMeshTile* tile, const float* qmin, const float* qmax,
										 const rgnGroundQueryQueryFilter* filter, rgnGroundQueryPolyQuery* query) const
{
	rgnGroundQueryAssert(m_nav);
	static const int batchSize = 32;
	rgnGroundQueryPolyRef polyRefs[batchSize];
	rgnGroundQueryPoly* polys[batchSize];
	int n = 0;
	auto collect = [&](rgnGroundQueryPolyRef reference, rgnGroundQueryPoly* polygon)
	{
		if (!filter->passFilter(reference, tile, polygon))
			return true;
		polyRefs[n] = reference;
		polys[n++] = polygon;
		if (n == batchSize)
		{
			query->process(tile, polys, polyRefs, batchSize);
			n = 0;
		}
		return true;
	};
	rgnGroundQueryVisitTilePolygons(tile, m_nav->getPolyRefBase(tile), qmin, qmax, collect);

	// Process the last polygons that didn't make a full batch.
	if (n > 0)
		query->process(tile, polys, polyRefs, n);
}

namespace {
class rgnGroundQueryCollectPolysQuery final : public rgnGroundQueryPolyQuery
{
	rgnGroundQueryPolyRef* m_polys;
	const int m_maxPolys;
	int m_numCollected{0};
	bool m_overflow{false};

public:
	rgnGroundQueryCollectPolysQuery(rgnGroundQueryPolyRef* polys, const int maxPolys)
		: m_polys(polys), m_maxPolys(maxPolys)
	{
	}

	~rgnGroundQueryCollectPolysQuery() override = default;
	rgnGroundQueryCollectPolysQuery(const rgnGroundQueryCollectPolysQuery&) = delete;
	rgnGroundQueryCollectPolysQuery& operator=(const rgnGroundQueryCollectPolysQuery&) = delete;
	rgnGroundQueryCollectPolysQuery(rgnGroundQueryCollectPolysQuery&&) = delete;
	rgnGroundQueryCollectPolysQuery& operator=(rgnGroundQueryCollectPolysQuery&&) = delete;

	int numCollected() const { return m_numCollected; }
	bool overflowed() const { return m_overflow; }

	void process(const rgnGroundQueryMeshTile* tile, rgnGroundQueryPoly** polys, rgnGroundQueryPolyRef* refs, int count) override
	{
		(void)tile;
		(void)polys;

		int numLeft = m_maxPolys - m_numCollected;
		int toCopy = count;
		if (toCopy > numLeft)
		{
			m_overflow = true;
			toCopy = numLeft;
		}

		std::memcpy(m_polys + m_numCollected, refs, static_cast<std::size_t>(toCopy) * sizeof(rgnGroundQueryPolyRef));
		m_numCollected += toCopy;
	}
};
} // namespace

/// @par
///
/// If no polygons are found, the function will return #RGN_GROUND_QUERY_SUCCESS with a
/// @p polyCount of zero.
///
/// If @p polys is too small to hold the entire result set, then the array will
/// be filled to capacity. The method of choosing which polygons from the
/// full set are included in the partial result set is undefined.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::queryPolygons(const float* center, const float* halfExtents,
									   const rgnGroundQueryQueryFilter* filter,
									   rgnGroundQueryPolyRef* polys, int* polyCount, const int maxPolys) const
{
	if (!polys || !polyCount || maxPolys < 0)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	rgnGroundQueryCollectPolysQuery collector(polys, maxPolys);

	rgnGroundQueryStatus status = queryPolygons(center, halfExtents, filter, &collector);
	if (rgnGroundQueryStatusFailed(status))
		return status;

	*polyCount = collector.numCollected();
	return collector.overflowed() ? RGN_GROUND_QUERY_SUCCESS | RGN_GROUND_QUERY_BUFFER_TOO_SMALL : RGN_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// The query will be invoked with batches of polygons. Polygons passed
/// to the query have bounding boxes that overlap with the center and halfExtents
/// passed to this function. The rgnGroundQueryPolyQuery::process function is invoked multiple
/// times until all overlapping polygons have been processed.
///
rgnGroundQueryStatus rgnGroundQueryNavMeshQuery::queryPolygons(const float* center, const float* halfExtents,
									   const rgnGroundQueryQueryFilter* filter, rgnGroundQueryPolyQuery* query) const
{
	rgnGroundQueryAssert(m_nav);

	if (!center || !rgnGroundQueryVisfinite(center) ||
		!halfExtents || !rgnGroundQueryVisfinite(halfExtents) ||
		!filter || !query)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	float bmin[3], bmax[3];
	rgnGroundQueryVsub(bmin, center, halfExtents);
	rgnGroundQueryVadd(bmax, center, halfExtents);

	// Find tiles the query touches.
	int minx = 0;
	int miny = 0;
	int maxx = 0;
	int maxy = 0;
	m_nav->calcTileLoc(bmin, &minx, &miny);
	m_nav->calcTileLoc(bmax, &maxx, &maxy);

	static const int MAX_NEIS = 32;
	const rgnGroundQueryMeshTile* neis[MAX_NEIS];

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

	return RGN_GROUND_QUERY_SUCCESS;
}
