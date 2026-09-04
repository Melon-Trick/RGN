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
#include <cfloat>

#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include "ground_query_tile_polygons.h"

namespace
{
void closestPointOnDetailEdges(const btsGroundQueryMeshTile* tile, const btsGroundQueryPoly* poly, const float* pos, float* closest, bool onlyBoundary)
{
	const unsigned int ip = static_cast<unsigned int>(poly - tile->polys);
	const btsGroundQueryPolyDetail* pd = &tile->detailMeshes[ip];

	float dmin = FLT_MAX;
	float tmin = 0.0F;
    const float* pmin = nullptr;
    const float* pmax = nullptr;

    for (int i = 0; i < pd->triCount; i++)
	{
		const unsigned char* tris = btsGroundQueryTupleAt(
			tile->detailTris, pd->triBase + static_cast<unsigned int>(i), 4);
		const int ANY_BOUNDARY_EDGE =
			(BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY << 0) | (BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY << 2) | (BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY << 4);
		if (onlyBoundary && (tris[3] & ANY_BOUNDARY_EDGE) == 0)
		{
			continue;
		}

		const float* v[3]{};
		for (int j = 0; j < 3; ++j)
		{
			if (tris[j] < poly->vertCount)
			{
				v[j] = btsGroundQueryTupleAt(tile->verts, poly->verts[tris[j]], 3);
			}
			else
			{
				v[j] = btsGroundQueryTupleAt(
					tile->detailVerts,
					pd->vertBase + static_cast<unsigned int>(tris[j] - poly->vertCount), 3);
			}
		}

		for (int k = 0, j = 2; k < 3; j = k++)
		{
			if ((btsGroundQueryGetDetailTriEdgeFlags(tris[3], j) & BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY) == 0 && (onlyBoundary || tris[j] < tris[k]))
			{
				// Only looking at boundary edges and this is internal, or
				// this is an inner edge that we will see again or have already seen.
				continue;
			}

			float t = 0.0F;
			float d = btsGroundQueryDistancePtSegSqr2D(pos, v[j], v[k], t);
			if (d < dmin)
			{
				dmin = d;
				tmin = t;
				pmin = v[j];
				pmax = v[k];
			}
		}
	}

	if (pmin != nullptr && pmax != nullptr)
		btsGroundQueryVlerp(closest, pmin, pmax, tmin);
	else
		btsGroundQueryVcopy(closest, pos);
}
}

bool btsGroundQueryNavMesh::getPolyHeight(const btsGroundQueryMeshTile* tile, const btsGroundQueryPoly* poly, const float* pos, float* height) const
{
	// Off-mesh connections do not have detail polys and getting height
	// over them does not make sense.
	if (poly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
		return false;

	const unsigned int ip = static_cast<unsigned int>(poly - tile->polys);
	const btsGroundQueryPolyDetail* pd = &tile->detailMeshes[ip];

	float verts[BTS_GROUND_QUERY_VERTS_PER_POLYGON * 3]{};
	const int nv = poly->vertCount;
	for (int i = 0; i < nv; ++i)
		btsGroundQueryVcopy(
			btsGroundQueryTupleAt(verts, i, 3),
			btsGroundQueryTupleAt(tile->verts, poly->verts[i], 3));

	if (!btsGroundQueryPointInPolygon(pos, verts, nv))
		return false;

	if (!height)
		return true;

	// Find height at the location.
	for (int j = 0; j < pd->triCount; ++j)
	{
		const unsigned char* t = btsGroundQueryTupleAt(
			tile->detailTris, pd->triBase + static_cast<unsigned int>(j), 4);
		const float* v[3]{};
		for (int k = 0; k < 3; ++k)
		{
			if (t[k] < poly->vertCount)
				v[k] = btsGroundQueryTupleAt(tile->verts, poly->verts[t[k]], 3);
			else
				v[k] = btsGroundQueryTupleAt(
					tile->detailVerts,
					pd->vertBase + static_cast<unsigned int>(t[k] - poly->vertCount), 3);
		}
		float h = 0.0F;
		if (btsGroundQueryClosestHeightPointTriangle(pos, v[0], v[1], v[2], h))
		{
			*height = h;
			return true;
		}
	}

	// If all triangle checks failed above (can happen with degenerate triangles
	// or larger floating point values) the point is on an edge, so just select
	// closest. This should almost never happen so the extra iteration here is
	// ok.
	float closest[3]{};
	closestPointOnDetailEdges(tile, poly, pos, closest, false);
	*height = closest[1];
	return true;
}

void btsGroundQueryNavMesh::closestPointOnPoly(btsGroundQueryPolyRef ref, const float* pos, float* closest, bool* posOverPoly) const
{
    const btsGroundQueryMeshTile* tile = nullptr;
    const btsGroundQueryPoly* poly = nullptr;
    getTileAndPolyByRefUnsafe(ref, &tile, &poly);

	btsGroundQueryVcopy(closest, pos);
	if (getPolyHeight(tile, poly, pos, &closest[1]))
	{
		if (posOverPoly)
			*posOverPoly = true;
		return;
	}

	if (posOverPoly)
		*posOverPoly = false;

	// Off-mesh connections don't have detail polygons.
	if (poly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
	{
		const float* v0 = btsGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
		const float* v1 = btsGroundQueryTupleAt(tile->verts, poly->verts[1], 3);
		float t = 0.0F;
		btsGroundQueryDistancePtSegSqr2D(pos, v0, v1, t);
		btsGroundQueryVlerp(closest, v0, v1, t);
		return;
	}

	// Outside poly that is not an offmesh connection.
	closestPointOnDetailEdges(tile, poly, pos, closest, true);
}

btsGroundQueryPolyRef btsGroundQueryNavMesh::findNearestPolyInTile(const btsGroundQueryMeshTile* tile,
										   const float* center, const float* halfExtents,
										   float* nearestPt) const
{
	float bmin[3]{};
	float bmax[3]{};
	btsGroundQueryVsub(bmin, center, halfExtents);
	btsGroundQueryVadd(bmax, center, halfExtents);

	// Get nearby polygons from proximity grid.
	btsGroundQueryPolyRef polys[128]{};
	int polyCount = queryPolygonsInTile(tile, bmin, bmax, polys, 128);

	// Find nearest polygon amongst the nearby polygons.
	btsGroundQueryPolyRef nearest = 0;
	float nearestDistanceSqr = FLT_MAX;
	for (int i = 0; i < polyCount; ++i)
	{
		btsGroundQueryPolyRef ref = polys[i];
		float closestPtPoly[3]{};
		float diff[3]{};
		bool posOverPoly = false;
		float d = 0.0F;
		closestPointOnPoly(ref, center, closestPtPoly, &posOverPoly);

		// If a point is directly over a polygon and closer than
		// climb height, favor that instead of straight line nearest point.
		btsGroundQueryVsub(diff, center, closestPtPoly);
		if (posOverPoly)
		{
			d = btsGroundQueryAbs(diff[1]) - tile->header->walkableClimb;
			d = d > 0 ? d*d : 0;
		}
		else
		{
			d = btsGroundQueryVlenSqr(diff);
		}

		if (d < nearestDistanceSqr)
		{
			btsGroundQueryVcopy(nearestPt, closestPtPoly);
			nearestDistanceSqr = d;
			nearest = ref;
		}
	}

	return nearest;
}

int btsGroundQueryNavMesh::queryPolygonsInTile(const btsGroundQueryMeshTile* tile, const float* qmin, const float* qmax,
								   btsGroundQueryPolyRef* polys, const int maxPolys) const
{
	int count = 0;
	const btsGroundQueryPolyRef base = getPolyRefBase(tile);
	auto collect = [&](btsGroundQueryPolyRef reference, btsGroundQueryPoly*)
	{
		if (count >= maxPolys)
			return false;
		polys[count++] = reference;
		return count < maxPolys;
	};
	btsGroundQueryVisitTilePolygons(tile, base, qmin, qmax, collect);
	return count;
}
