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
#include <cmath>

#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include "ground_query_mesh_connectivity.h"

namespace
{
unsigned int allocateLink(btsGroundQueryMeshTile* tile)
{
    if (tile->linksFreeList == BTS_GROUND_QUERY_NULL_LINK)
        return BTS_GROUND_QUERY_NULL_LINK;
    const unsigned int link = tile->linksFreeList;
    tile->linksFreeList = tile->links[link].next;
    return link;
}

void releaseLink(btsGroundQueryMeshTile* tile, const unsigned int link)
{
    tile->links[link].next = tile->linksFreeList;
    tile->linksFreeList = link;
}
} // namespace

int btsGroundQueryNavMesh::findConnectingPolys(const float* va, const float* vb,
								   const btsGroundQueryMeshTile* tile, int side,
								   btsGroundQueryPolyRef* con, float* conarea, int maxcon) const
{
	if (!tile) return 0;

	float amin[2]{};
	float amax[2]{};
	if (!btsGroundQueryCalculateSlabEndPoints(va, vb, amin, amax, side))
		return 0;
	const float apos = btsGroundQueryGetSlabCoordinate(va, side);

	// Remove links pointing to 'side' and compact the links array.
	float bmin[2]{};
	float bmax[2]{};
	unsigned short m = BTS_GROUND_QUERY_EXT_LINK | static_cast<unsigned short>(side);
	int n = 0;

	btsGroundQueryPolyRef base = getPolyRefBase(tile);

	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		btsGroundQueryPoly* poly = &tile->polys[i];
		const int nv = poly->vertCount;
		for (int j = 0; j < nv; ++j)
		{
			// Skip edges which do not point to the right side.
			if (poly->neis[j] != m) continue;

			const float* vc = btsGroundQueryTupleAt(tile->verts, poly->verts[j], 3);
			const float* vd = btsGroundQueryTupleAt(
				tile->verts, poly->verts[(j + 1) % nv], 3);
			const float bpos = btsGroundQueryGetSlabCoordinate(vc, side);

			// Segments are not close enough.
			if (btsGroundQueryAbs(apos-bpos) > 0.01f)
				continue;

			// Check if the segments touch.
			if (!btsGroundQueryCalculateSlabEndPoints(vc, vd, bmin, bmax, side))
				continue;

			if (!btsGroundQueryOverlapSlabs(amin,amax, bmin,bmax, 0.01f, tile->header->walkableClimb)) continue;

			// Add return value.
			if (n < maxcon)
			{
				float* connectionArea = btsGroundQueryTupleAt(conarea, n, 2);
				connectionArea[0] = btsGroundQueryMax(amin[0], bmin[0]);
				connectionArea[1] = btsGroundQueryMin(amax[0], bmax[0]);
				con[n] = base | static_cast<btsGroundQueryPolyRef>(i);
				n++;
			}
			break;
		}
	}
	return n;
}

void btsGroundQueryNavMesh::unconnectLinks(
	btsGroundQueryMeshTile* tile, btsGroundQueryMeshTile* target) const
{
	if (!tile || !target) return;

	const unsigned int targetNum = decodePolyIdTile(getTileRef(target));

	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		btsGroundQueryPoly* poly = &tile->polys[i];
		unsigned int j = poly->firstLink;
		unsigned int pj = BTS_GROUND_QUERY_NULL_LINK;
		while (j != BTS_GROUND_QUERY_NULL_LINK)
		{
			if (decodePolyIdTile(tile->links[j].ref) == targetNum)
			{
				// Remove link.
				unsigned int nj = tile->links[j].next;
				if (pj == BTS_GROUND_QUERY_NULL_LINK)
					poly->firstLink = nj;
				else
					tile->links[pj].next = nj;
				releaseLink(tile, j);
				j = nj;
			}
			else
			{
				// Advance
				pj = j;
				j = tile->links[j].next;
			}
		}
	}
}

void btsGroundQueryNavMesh::connectExtLinks(btsGroundQueryMeshTile* tile, btsGroundQueryMeshTile* target, int side)
{
	if (!tile) return;

	// Connect border links.
	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		btsGroundQueryPoly* poly = &tile->polys[i];

		// Create new links.
//		unsigned short m = BTS_GROUND_QUERY_EXT_LINK | (unsigned short)side;

		const int nv = poly->vertCount;
		for (int j = 0; j < nv; ++j)
		{
			// Skip non-portal edges.
			if ((poly->neis[j] & BTS_GROUND_QUERY_EXT_LINK) == 0)
				continue;

			const int dir = (poly->neis[j] & 0xff);
			if (side != -1 && dir != side)
				continue;

			// Create new links
			const float* va = btsGroundQueryTupleAt(tile->verts, poly->verts[j], 3);
			const float* vb = btsGroundQueryTupleAt(
				tile->verts, poly->verts[(j + 1) % nv], 3);
			btsGroundQueryPolyRef nei[4]{};
			float neia[4 * 2]{};
			int nnei = findConnectingPolys(va,vb, target, btsGroundQueryOppositeTile(dir), nei,neia,4);
			for (int k = 0; k < nnei; ++k)
			{
				unsigned int idx = allocateLink(tile);
				if (idx != BTS_GROUND_QUERY_NULL_LINK)
				{
					btsGroundQueryLink* link = &tile->links[idx];
					link->ref = nei[k];
					link->edge = static_cast<unsigned char>(j);
					link->side = static_cast<unsigned char>(dir);

					link->next = poly->firstLink;
					poly->firstLink = idx;

					// Compress portal limits to a byte value.
					if (dir == 0 || dir == 4)
					{
						const float* connectionArea = btsGroundQueryTupleAt(neia, k, 2);
						float tmin = (connectionArea[0] - va[2]) / (vb[2] - va[2]);
						float tmax = (connectionArea[1] - va[2]) / (vb[2] - va[2]);
						if (tmin > tmax)
							btsGroundQuerySwap(tmin,tmax);
						link->bmin = static_cast<unsigned char>(
							std::round(btsGroundQueryClamp(tmin, 0.0F, 1.0F) * 255.0F));
						link->bmax = static_cast<unsigned char>(
							std::round(btsGroundQueryClamp(tmax, 0.0F, 1.0F) * 255.0F));
					}
					else if (dir == 2 || dir == 6)
					{
						const float* connectionArea = btsGroundQueryTupleAt(neia, k, 2);
						float tmin = (connectionArea[0] - va[0]) / (vb[0] - va[0]);
						float tmax = (connectionArea[1] - va[0]) / (vb[0] - va[0]);
						if (tmin > tmax)
							btsGroundQuerySwap(tmin,tmax);
						link->bmin = static_cast<unsigned char>(
							std::round(btsGroundQueryClamp(tmin, 0.0F, 1.0F) * 255.0F));
						link->bmax = static_cast<unsigned char>(
							std::round(btsGroundQueryClamp(tmax, 0.0F, 1.0F) * 255.0F));
					}
				}
			}
		}
	}
}

void btsGroundQueryNavMesh::connectExtOffMeshLinks(btsGroundQueryMeshTile* tile, btsGroundQueryMeshTile* target, int side)
{
	if (!tile || !target) return;

	// Connect off-mesh links.
	// We are interested on links which land from target tile to this tile.
	const unsigned char oppositeSide = (side == -1) ? 0xff : static_cast<unsigned char>(btsGroundQueryOppositeTile(side));

	for (int i = 0; i < target->header->offMeshConCount; ++i)
	{
		btsGroundQueryOffMeshConnection* targetCon = &target->offMeshCons[i];
		if (targetCon->side != oppositeSide)
			continue;

		btsGroundQueryPoly* targetPoly = &target->polys[targetCon->poly];
		// Skip off-mesh connections which start location could not be connected at all.
		if (targetPoly->firstLink == BTS_GROUND_QUERY_NULL_LINK)
			continue;

		const float halfExtents[3] = { targetCon->rad, target->header->walkableClimb, targetCon->rad };

		// Find polygon to connect to.
		const float* p = &targetCon->pos[3];
		float nearestPt[3]{};
		btsGroundQueryPolyRef ref = findNearestPolyInTile(tile, p, halfExtents, nearestPt);
		if (!ref)
			continue;
		// findNearestPoly may return too optimistic results, further check to make sure.
		if (btsGroundQuerySqr(nearestPt[0]-p[0])+btsGroundQuerySqr(nearestPt[2]-p[2]) > btsGroundQuerySqr(targetCon->rad))
			continue;
		// Make sure the location is on current mesh.
		float* v = btsGroundQueryTupleAt(target->verts, targetPoly->verts[1], 3);
		btsGroundQueryVcopy(v, nearestPt);

		// Link off-mesh connection to target poly.
		unsigned int idx = allocateLink(target);
		if (idx != BTS_GROUND_QUERY_NULL_LINK)
		{
			btsGroundQueryLink* link = &target->links[idx];
			link->ref = ref;
			link->edge = static_cast<unsigned char>(1);
			link->side = oppositeSide;
			link->bmin = link->bmax = 0;
			// Add to linked list.
			link->next = targetPoly->firstLink;
			targetPoly->firstLink = idx;
		}

		// Link target poly to off-mesh connection.
		if (targetCon->flags & BTS_GROUND_QUERY_OFFMESH_CON_BIDIR)
		{
			unsigned int tidx = allocateLink(tile);
			if (tidx != BTS_GROUND_QUERY_NULL_LINK)
			{
				const unsigned short landPolyIdx = static_cast<unsigned short>(decodePolyIdPoly(ref));
				btsGroundQueryPoly* landPoly = &tile->polys[landPolyIdx];
				btsGroundQueryLink* link = &tile->links[tidx];
				link->ref = getPolyRefBase(target) | static_cast<btsGroundQueryPolyRef>(targetCon->poly);
				link->edge = 0xff;
				link->side = static_cast<unsigned char>(side == -1 ? 0xff : side);
				link->bmin = link->bmax = 0;
				// Add to linked list.
				link->next = landPoly->firstLink;
				landPoly->firstLink = tidx;
			}
		}
	}

}

void btsGroundQueryNavMesh::connectIntLinks(btsGroundQueryMeshTile* tile) const
{
	if (!tile) return;

	btsGroundQueryPolyRef base = getPolyRefBase(tile);

	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		btsGroundQueryPoly* poly = &tile->polys[i];
		poly->firstLink = BTS_GROUND_QUERY_NULL_LINK;

		if (poly->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
			continue;

		// Build edge links backwards so that the links will be
		// in the linked list from lowest index to highest.
		for (int j = poly->vertCount-1; j >= 0; --j)
		{
			// Skip hard and non-internal edges.
			if (poly->neis[j] == 0 || (poly->neis[j] & BTS_GROUND_QUERY_EXT_LINK)) continue;

			unsigned int idx = allocateLink(tile);
			if (idx != BTS_GROUND_QUERY_NULL_LINK)
			{
				btsGroundQueryLink* link = &tile->links[idx];
				link->ref = base | static_cast<btsGroundQueryPolyRef>(poly->neis[j]-1);
				link->edge = static_cast<unsigned char>(j);
				link->side = 0xff;
				link->bmin = link->bmax = 0;
				// Add to linked list.
				link->next = poly->firstLink;
				poly->firstLink = idx;
			}
		}
	}
}

void btsGroundQueryNavMesh::baseOffMeshLinks(btsGroundQueryMeshTile* tile)
{
	if (!tile) return;

	btsGroundQueryPolyRef base = getPolyRefBase(tile);

	// Base off-mesh connection start points.
	for (int i = 0; i < tile->header->offMeshConCount; ++i)
	{
		btsGroundQueryOffMeshConnection* con = &tile->offMeshCons[i];
		btsGroundQueryPoly* poly = &tile->polys[con->poly];

		const float halfExtents[3] = { con->rad, tile->header->walkableClimb, con->rad };

		// Find polygon to connect to.
		const float* p = &con->pos[0]; // First vertex
		float nearestPt[3]{};
		btsGroundQueryPolyRef ref = findNearestPolyInTile(tile, p, halfExtents, nearestPt);
		if (!ref) continue;
		// findNearestPoly may return too optimistic results, further check to make sure.
		if (btsGroundQuerySqr(nearestPt[0]-p[0])+btsGroundQuerySqr(nearestPt[2]-p[2]) > btsGroundQuerySqr(con->rad))
			continue;
		// Make sure the location is on current mesh.
		float* v = btsGroundQueryTupleAt(tile->verts, poly->verts[0], 3);
		btsGroundQueryVcopy(v, nearestPt);

		// Link off-mesh connection to target poly.
		unsigned int idx = allocateLink(tile);
		if (idx != BTS_GROUND_QUERY_NULL_LINK)
		{
			btsGroundQueryLink* link = &tile->links[idx];
			link->ref = ref;
			link->edge = static_cast<unsigned char>(0);
			link->side = 0xff;
			link->bmin = link->bmax = 0;
			// Add to linked list.
			link->next = poly->firstLink;
			poly->firstLink = idx;
		}

		// Start end-point is always connect back to off-mesh connection.
		unsigned int tidx = allocateLink(tile);
		if (tidx != BTS_GROUND_QUERY_NULL_LINK)
		{
			const unsigned short landPolyIdx = static_cast<unsigned short>(decodePolyIdPoly(ref));
			btsGroundQueryPoly* landPoly = &tile->polys[landPolyIdx];
			btsGroundQueryLink* link = &tile->links[tidx];
			link->ref = base | static_cast<btsGroundQueryPolyRef>(con->poly);
			link->edge = 0xff;
			link->side = 0xff;
			link->bmin = link->bmax = 0;
			// Add to linked list.
			link->next = landPoly->firstLink;
			landPoly->firstLink = tidx;
		}
	}
}
