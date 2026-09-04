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
#include <cmath>
#include <cstring>
#include <new>

#include "ground_query_mesh.h"
#include "ground_query_mesh_builder.h"
#include "ground_query_mesh_connectivity.h"
#include "ground_query_common.h"
#include "ground_query_allocation.h"
#include "ground_query_status.h"
#include "ground_query_tile_polygons.h"


inline int computeTileHash(int x, int y, const int mask)
{
	constexpr unsigned int h1 = 0x8da6b343U;
	constexpr unsigned int h2 = 0xd8163841U;
	const unsigned int value = h1 * static_cast<unsigned int>(x)
		+ h2 * static_cast<unsigned int>(y);
	return static_cast<int>(value & static_cast<unsigned int>(mask));
}

template <typename TilePointer>
int collectTilesAt(btsGroundQueryMeshTile* tile, const int x, const int y,
				   TilePointer* tiles, const int maxTiles)
{
	int count = 0;
	while (tile)
	{
		if (tile->header && tile->header->x == x && tile->header->y == y)
		{
			if (count < maxTiles)
				tiles[count++] = tile;
		}
		tile = tile->next;
	}
	return count;
}

inline unsigned int allocLink(btsGroundQueryMeshTile* tile)
{
	if (tile->linksFreeList == BTS_GROUND_QUERY_NULL_LINK)
		return BTS_GROUND_QUERY_NULL_LINK;
	unsigned int link = tile->linksFreeList;
	tile->linksFreeList = tile->links[link].next;
	return link;
}

inline void freeLink(btsGroundQueryMeshTile* tile, unsigned int link)
{
	tile->links[link].next = tile->linksFreeList;
	tile->linksFreeList = link;
}


btsGroundQueryNavMesh* btsGroundQueryAllocNavMesh()
{
	void* mem = btsGroundQueryAlloc(sizeof(btsGroundQueryNavMesh), BTS_GROUND_QUERY_ALLOC_PERM);
	if (!mem)
        return nullptr;
    return new(mem) btsGroundQueryNavMesh;
}

/// @par
///
/// This function will only free the memory for tiles with the #BTS_GROUND_QUERY_TILE_FREE_DATA
/// flag set.
void btsGroundQueryFreeNavMesh(btsGroundQueryNavMesh* navmesh)
{
	if (!navmesh) return;
	navmesh->~btsGroundQueryNavMesh();
	btsGroundQueryFree(navmesh);
}

//////////////////////////////////////////////////////////////////////////////////////////

/**
@class btsGroundQueryNavMesh

The navigation mesh consists of one or more tiles defining three primary types of structural data:

A polygon mesh which defines most of the navigation graph. (See btsGroundBuildPolyMesh for its structure.)
A detail mesh used for determining surface height on the polygon mesh. (See btsGroundBuildPolyMeshDetail for its structure.)
Off-mesh connections, which define custom point-to-point edges within the navigation graph.

The general build process is as follows:

-# Create btsGroundBuildPolyMesh and btsGroundBuildPolyMeshDetail data using the BTS Ground Builder build pipeline.
-# Optionally, create off-mesh connection data.
-# Combine the source data into a btsGroundQueryNavMeshCreateParams structure.
-# Create a tile data array using btsGroundQueryCreateNavMeshData().
-# Allocate at btsGroundQueryNavMesh object and initialize it. (For single tile navigation meshes,
   the tile data is loaded during this step.)
-# For multi-tile navigation meshes, load the tile data using btsGroundQueryNavMesh::addTile().

Notes:

- This class is usually used in conjunction with the btsGroundQueryNavMeshQuery class for pathfinding.
- Technically, all navigation meshes are tiled. A 'solo' mesh is simply a navigation mesh initialized
  to have only a single tile.
- This class does not implement any asynchronous methods. So the ::btsGroundQueryStatus result of all methods will
  always contain either a success or failure flag.

@see btsGroundQueryNavMeshQuery, btsGroundQueryCreateNavMeshData, btsGroundQueryNavMeshCreateParams, #btsGroundQueryAllocNavMesh, #btsGroundQueryFreeNavMesh
*/

btsGroundQueryNavMesh::btsGroundQueryNavMesh() :
	m_params{},
	m_tileLutSize(0),
	m_tileLutMask(0),
	m_posLookup(nullptr),
	m_nextFree(nullptr),
	m_tiles(nullptr)
#ifndef BTS_GROUND_QUERY_POLYREF64
	, m_saltBits(0)
	, m_tileBits(0)
	, m_polyBits(0)
#endif
{
}

btsGroundQueryNavMesh::~btsGroundQueryNavMesh()
{
	for (int i = 0; i < m_params.maxTiles; ++i)
	{
		if (m_tiles[i].flags & BTS_GROUND_QUERY_TILE_FREE_DATA)
		{
			btsGroundQueryFree(m_tiles[i].data);
            m_tiles[i].data = nullptr;
            m_tiles[i].dataSize = 0;
		}
	}
	btsGroundQueryFree(static_cast<void*>(m_posLookup));
	btsGroundQueryFree(m_tiles);
}

btsGroundQueryStatus btsGroundQueryNavMesh::init(const btsGroundQueryNavMeshParams* params)
{
	if (!params || params->maxTiles <= 0 || params->maxPolys <= 0
		|| !(params->tileWidth > 0.0F) || !(params->tileHeight > 0.0F)
		|| m_tiles || m_posLookup)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	const unsigned int tileLookupSize =
		btsGroundQueryNextPow2(static_cast<unsigned int>(params->maxTiles / 4));
	const int newTileLookupSize = tileLookupSize == 0U ? 1 : static_cast<int>(tileLookupSize);

#ifndef BTS_GROUND_QUERY_POLYREF64
	const unsigned int newTileBits =
		btsGroundQueryIlog2(btsGroundQueryNextPow2(static_cast<unsigned int>(params->maxTiles)));
	const unsigned int newPolyBits =
		btsGroundQueryIlog2(btsGroundQueryNextPow2(static_cast<unsigned int>(params->maxPolys)));
	if (newTileBits + newPolyBits > 31U)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const unsigned int newSaltBits = btsGroundQueryMin(31U, 32U - newTileBits - newPolyBits);
	if (newSaltBits < 10U)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
#endif

	const size_t tileBytes = sizeof(btsGroundQueryMeshTile)
		* static_cast<size_t>(params->maxTiles);
	const size_t lookupBytes = sizeof(btsGroundQueryMeshTile*)
		* static_cast<size_t>(newTileLookupSize);
	auto* newTiles = static_cast<btsGroundQueryMeshTile*>(
		btsGroundQueryAlloc(tileBytes, BTS_GROUND_QUERY_ALLOC_PERM));
	if (!newTiles)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	auto** newPositionLookup = static_cast<btsGroundQueryMeshTile**>(
		btsGroundQueryAlloc(lookupBytes, BTS_GROUND_QUERY_ALLOC_PERM));
	if (!newPositionLookup)
	{
		btsGroundQueryFree(newTiles);
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	}

	std::memset(newTiles, 0, tileBytes);
	std::memset(static_cast<void*>(newPositionLookup), 0, lookupBytes);

	m_params = *params;
	m_tileLutSize = newTileLookupSize;
	m_tileLutMask = newTileLookupSize - 1;
	m_tiles = newTiles;
	m_posLookup = newPositionLookup;
	m_nextFree = nullptr;
	for (int i = m_params.maxTiles - 1; i >= 0; --i)
	{
		m_tiles[i].salt = 1;
		m_tiles[i].next = m_nextFree;
		m_nextFree = &m_tiles[i];
	}

	// Init ID generator values.
#ifndef BTS_GROUND_QUERY_POLYREF64
	m_tileBits = newTileBits;
	m_polyBits = newPolyBits;
	m_saltBits = newSaltBits;
#endif

	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::init(unsigned char* data, const int dataSize, const int flags)
{
	if (!data || dataSize < static_cast<int>(sizeof(btsGroundQueryMeshHeader)))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// Make sure the data is in right format.
	btsGroundQueryMeshHeader* header = reinterpret_cast<btsGroundQueryMeshHeader*>(data);
	if (header->magic != BTS_GROUND_QUERY_NAVMESH_MAGIC)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_MAGIC;
	if (header->version != BTS_GROUND_QUERY_NAVMESH_VERSION)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_VERSION;

	btsGroundQueryNavMeshParams params;
	btsGroundQueryVcopy(params.orig, header->bmin);
	params.tileWidth = header->bmax[0] - header->bmin[0];
	params.tileHeight = header->bmax[2] - header->bmin[2];
	params.maxTiles = 1;
	params.maxPolys = header->polyCount;

	btsGroundQueryStatus status = init(&params);
	if (btsGroundQueryStatusFailed(status))
		return status;

    return addTile(data, dataSize, flags, 0, nullptr);
}

/// @par
///
/// @note The parameters are created automatically when the single tile
/// initialization is performed.
const btsGroundQueryNavMeshParams* btsGroundQueryNavMesh::getParams() const
{
	return &m_params;
}

//////////////////////////////////////////////////////////////////////////////////////////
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
				freeLink(tile, j);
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
				unsigned int idx = allocLink(tile);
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
		unsigned int idx = allocLink(target);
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
			unsigned int tidx = allocLink(tile);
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

			unsigned int idx = allocLink(tile);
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
		unsigned int idx = allocLink(tile);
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
		unsigned int tidx = allocLink(tile);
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

/// @par
///
/// The add operation will fail if the data is in the wrong format, the allocated tile
/// space is full, or there is a tile already at the specified reference.
///
/// The lastRef parameter is used to restore a tile with the same tile
/// reference it had previously used.  In this case the #btsGroundQueryPolyRef's for the
/// tile will be restored to the same values they were before the tile was
/// removed.
///
/// The nav mesh assumes exclusive access to the data passed and will make
/// changes to the dynamic portion of the data. For that reason the data
/// should not be reused in other nav meshes until the tile has been successfully
/// removed from this nav mesh.
///
/// @see btsGroundQueryCreateNavMeshData, #removeTile
btsGroundQueryStatus btsGroundQueryNavMesh::addTile(unsigned char* data, int dataSize, int flags,
							btsGroundQueryTileRef lastRef, btsGroundQueryTileRef* result)
{
	if (result)
		*result = 0;
	if (!data || dataSize < static_cast<int>(sizeof(btsGroundQueryMeshHeader))
		|| !m_tiles || !m_posLookup)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	// Make sure the data is in right format.
	btsGroundQueryMeshHeader* header = reinterpret_cast<btsGroundQueryMeshHeader*>(data);
	if (header->magic != BTS_GROUND_QUERY_NAVMESH_MAGIC)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_MAGIC;
	if (header->version != BTS_GROUND_QUERY_NAVMESH_VERSION)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_VERSION;
	if (header->maxLinkCount <= 0 || header->offMeshBase < 0
		|| header->offMeshConCount < 0 || header->offMeshBase > header->polyCount
		|| header->offMeshConCount > header->polyCount - header->offMeshBase
		|| header->detailMeshCount != header->offMeshBase)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	btsGroundQueryNavMeshDataLayout layout{};
	const btsGroundQueryNavMeshDataStatus layoutStatus =
		btsGroundQueryCalculateNavMeshDataLayout(
			header->vertCount, header->polyCount, header->maxLinkCount,
			header->detailMeshCount, header->detailVertCount, header->detailTriCount,
			header->offMeshConCount, header->bvNodeCount, layout);
	if (layoutStatus != BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS
		|| dataSize < layout.dataSize)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

#ifndef BTS_GROUND_QUERY_POLYREF64
	// Do not allow adding more polygons than specified in the NavMesh's maxPolys constraint.
	// Otherwise, the poly ID cannot be represented with the given number of bits.
	if (m_polyBits < btsGroundQueryIlog2(btsGroundQueryNextPow2(static_cast<unsigned int>(header->polyCount))))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
#endif

	// Make sure the location is free.
	if (getTileAt(header->x, header->y, header->layer))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_ALREADY_OCCUPIED;

	// Allocate a tile.
	btsGroundQueryMeshTile* tile = nullptr;
	if (!lastRef)
	{
		if (m_nextFree)
		{
			tile = m_nextFree;
			m_nextFree = tile->next;
			tile->next = nullptr;
		}
	}
	else
	{
		// Try to relocate the tile to specific index with same salt.
		const unsigned int tileIndex =
			decodePolyIdTile(static_cast<btsGroundQueryPolyRef>(lastRef));
		if (tileIndex >= static_cast<unsigned int>(m_params.maxTiles))
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
		// Try to find the specific tile id from the free list.
		btsGroundQueryMeshTile* target = &m_tiles[tileIndex];
		btsGroundQueryMeshTile* prev = nullptr;
		tile = m_nextFree;
		while (tile && tile != target)
		{
			prev = tile;
			tile = tile->next;
		}
		// Could not find the correct location.
		if (tile != target)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
		// Remove from freelist
		if (!prev)
			m_nextFree = tile->next;
		else
			prev->next = tile->next;

		// Restore salt.
		tile->salt = decodePolyIdSalt(static_cast<btsGroundQueryPolyRef>(lastRef));
	}

	// Make sure we could allocate a tile.
	if (!tile)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;

	// Insert tile into the position lut.
	const int h = computeTileHash(header->x, header->y, m_tileLutMask);
	tile->next = m_posLookup[h];
	m_posLookup[h] = tile;

	// Patch header pointers from the same checked layout used by serialization.
	unsigned char* d = data + layout.headerSize;
	tile->verts = btsGroundQueryGetThenAdvanceBufferPointer<float>(d, layout.verticesSize);
	tile->polys = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPoly>(d, layout.polygonsSize);
	tile->links = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryLink>(d, layout.linksSize);
	tile->detailMeshes = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPolyDetail>(
		d, layout.detailMeshesSize);
	tile->detailVerts = btsGroundQueryGetThenAdvanceBufferPointer<float>(
		d, layout.detailVerticesSize);
	tile->detailTris = btsGroundQueryGetThenAdvanceBufferPointer<unsigned char>(
		d, layout.detailTrianglesSize);
	tile->bvTree = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryBVNode>(
		d, layout.boundingVolumeTreeSize);
	tile->offMeshCons = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryOffMeshConnection>(
		d, layout.offMeshConnectionsSize);

	// If there are no items in the bvtree, reset the tree pointer.
	if (layout.boundingVolumeTreeSize == 0U)
		tile->bvTree = nullptr;

    // Build links freelist
	tile->linksFreeList = 0;
	tile->links[header->maxLinkCount-1].next = BTS_GROUND_QUERY_NULL_LINK;
	for (int i = 0; i < header->maxLinkCount-1; ++i)
		tile->links[i].next = i+1;

	// Init tile.
	tile->header = header;
	tile->data = data;
	tile->dataSize = dataSize;
	tile->flags = flags;

	connectIntLinks(tile);

	// Base off-mesh connections to their starting polygons and connect connections inside the tile.
	baseOffMeshLinks(tile);
	connectExtOffMeshLinks(tile, tile, -1);

	// Create connections with neighbour tiles.
	constexpr int maximumNeighbourTileCount = 32;
	btsGroundQueryMeshTile* neighbours[maximumNeighbourTileCount]{};
	int neighbourCount = 0;

	// Connect with layers in current tile.
	neighbourCount = getTilesAt(
		header->x, header->y, neighbours, maximumNeighbourTileCount);
	for (int j = 0; j < neighbourCount; ++j)
	{
		if (neighbours[j] == tile)
			continue;

		connectExtLinks(tile, neighbours[j], -1);
		connectExtLinks(neighbours[j], tile, -1);
		connectExtOffMeshLinks(tile, neighbours[j], -1);
		connectExtOffMeshLinks(neighbours[j], tile, -1);
	}

	// Connect with neighbour tiles.
	for (int i = 0; i < 8; ++i)
	{
		neighbourCount = getNeighbourTilesAt(
			header->x, header->y, i, neighbours, maximumNeighbourTileCount);
		for (int j = 0; j < neighbourCount; ++j)
		{
			connectExtLinks(tile, neighbours[j], i);
			connectExtLinks(neighbours[j], tile, btsGroundQueryOppositeTile(i));
			connectExtOffMeshLinks(tile, neighbours[j], i);
			connectExtOffMeshLinks(neighbours[j], tile, btsGroundQueryOppositeTile(i));
		}
	}

	if (result)
		*result = getTileRef(tile);

	return BTS_GROUND_QUERY_SUCCESS;
}

const btsGroundQueryMeshTile* btsGroundQueryNavMesh::getTileAt(const int x, const int y, const int layer) const
{
	if (!m_posLookup)
		return nullptr;

	// Find tile based on hash.
	const int h = computeTileHash(x, y, m_tileLutMask);
	btsGroundQueryMeshTile* tile = m_posLookup[h];
	while (tile)
	{
		if (tile->header &&
			tile->header->x == x &&
			tile->header->y == y &&
			tile->header->layer == layer)
		{
			return tile;
		}
		tile = tile->next;
	}
    return nullptr;
}

int btsGroundQueryNavMesh::getNeighbourTilesAt(const int x, const int y, const int side, btsGroundQueryMeshTile** tiles, const int maxTiles) const
{
	if (!tiles || maxTiles <= 0)
		return 0;

	int nx = x, ny = y;
	switch (side)
	{
		case 0: nx++; break;
		case 1: nx++; ny++; break;
		case 2: ny++; break;
		case 3: nx--; ny++; break;
		case 4: nx--; break;
		case 5: nx--; ny--; break;
		case 6: ny--; break;
		case 7: nx++; ny--; break;
		default: return 0;
	};

	return getTilesAt(nx, ny, tiles, maxTiles);
}

int btsGroundQueryNavMesh::getTilesAt(const int x, const int y, btsGroundQueryMeshTile** tiles, const int maxTiles) const
{
	if (!m_posLookup || !tiles || maxTiles <= 0)
		return 0;
	const int hash = computeTileHash(x, y, m_tileLutMask);
	return collectTilesAt(m_posLookup[hash], x, y, tiles, maxTiles);
}

/// @par
///
/// This function will not fail if the tiles array is too small to hold the
/// entire result set.  It will simply fill the array to capacity.
int btsGroundQueryNavMesh::getTilesAt(const int x, const int y, btsGroundQueryMeshTile const** tiles, const int maxTiles) const
{
	if (!m_posLookup || !tiles || maxTiles <= 0)
		return 0;
	const int hash = computeTileHash(x, y, m_tileLutMask);
	return collectTilesAt(m_posLookup[hash], x, y, tiles, maxTiles);
}


btsGroundQueryTileRef btsGroundQueryNavMesh::getTileRefAt(const int x, const int y, const int layer) const
{
	if (!m_posLookup)
		return 0;

	// Find tile based on hash.
	const int h = computeTileHash(x, y, m_tileLutMask);
	btsGroundQueryMeshTile* tile = m_posLookup[h];
	while (tile)
	{
		if (tile->header &&
			tile->header->x == x &&
			tile->header->y == y &&
			tile->header->layer == layer)
		{
			return getTileRef(tile);
		}
		tile = tile->next;
	}
	return 0;
}

const btsGroundQueryMeshTile* btsGroundQueryNavMesh::getTileByRef(btsGroundQueryTileRef ref) const
{
	if (!ref)
        return nullptr;
    unsigned int tileIndex = decodePolyIdTile(static_cast<btsGroundQueryPolyRef>(ref));
	unsigned int tileSalt = decodePolyIdSalt(static_cast<btsGroundQueryPolyRef>(ref));
	if (static_cast<int>(tileIndex) >= m_params.maxTiles)
        return nullptr;
    const btsGroundQueryMeshTile* tile = &m_tiles[tileIndex];
	if (tile->salt != tileSalt)
        return nullptr;
    return tile;
}

int btsGroundQueryNavMesh::getMaxTiles() const
{
	return m_params.maxTiles;
}

btsGroundQueryMeshTile* btsGroundQueryNavMesh::getTile(int i)
{
	return &m_tiles[i];
}

const btsGroundQueryMeshTile* btsGroundQueryNavMesh::getTile(int i) const
{
	return &m_tiles[i];
}

void btsGroundQueryNavMesh::calcTileLoc(const float* pos, int* tx, int* ty) const
{
	*tx = static_cast<int>(std::floor((pos[0] - m_params.orig[0]) / m_params.tileWidth));
	*ty = static_cast<int>(std::floor((pos[2] - m_params.orig[2]) / m_params.tileHeight));
}

btsGroundQueryStatus btsGroundQueryNavMesh::getTileAndPolyByRef(const btsGroundQueryPolyRef ref, const btsGroundQueryMeshTile** tile, const btsGroundQueryPoly** poly) const
{
	if (!ref || !tile || !poly)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	unsigned int salt = 0;
	unsigned int it = 0;
	unsigned int ip = 0;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_params.maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
    if (m_tiles[it].salt != salt || m_tiles[it].header == nullptr)
        return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
    if (ip >= static_cast<unsigned int>(m_tiles[it].header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	*tile = &m_tiles[it];
	*poly = &m_tiles[it].polys[ip];
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::getMutableTileAndPolyByRef(
	const btsGroundQueryPolyRef ref, btsGroundQueryMeshTile** tile, btsGroundQueryPoly** poly)
{
	if (!tile || !poly)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	const btsGroundQueryMeshTile* resolvedTile = nullptr;
	const btsGroundQueryPoly* resolvedPoly = nullptr;
	const btsGroundQueryStatus status =
		getTileAndPolyByRef(ref, &resolvedTile, &resolvedPoly);
	if (btsGroundQueryStatusFailed(status))
		return status;
	*tile = const_cast<btsGroundQueryMeshTile*>(resolvedTile);
	*poly = const_cast<btsGroundQueryPoly*>(resolvedPoly);
	return BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// @warning Only use this function if it is known that the provided polygon
/// reference is valid. This function is faster than #getTileAndPolyByRef, but
/// it does not validate the reference.
void btsGroundQueryNavMesh::getTileAndPolyByRefUnsafe(const btsGroundQueryPolyRef ref, const btsGroundQueryMeshTile** tile, const btsGroundQueryPoly** poly) const
{
	unsigned int salt = 0;
	unsigned int it = 0;
	unsigned int ip = 0;
	decodePolyId(ref, salt, it, ip);
	*tile = &m_tiles[it];
	*poly = &m_tiles[it].polys[ip];
}

bool btsGroundQueryNavMesh::isValidPolyRef(btsGroundQueryPolyRef ref) const
{
	if (!ref) return false;
	unsigned int salt = 0;
	unsigned int it = 0;
	unsigned int ip = 0;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_params.maxTiles)) return false;
    if (m_tiles[it].salt != salt || m_tiles[it].header == nullptr)
        return false;
    if (ip >= static_cast<unsigned int>(m_tiles[it].header->polyCount)) return false;
	return true;
}

/// @par
///
/// This function returns the data for the tile so that, if desired,
/// it can be added back to the navigation mesh at a later point.
///
/// @see #addTile
btsGroundQueryStatus btsGroundQueryNavMesh::removeTile(btsGroundQueryTileRef ref, unsigned char** data, int* dataSize)
{
	if (!ref)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const unsigned int tileIndex = decodePolyIdTile(static_cast<btsGroundQueryPolyRef>(ref));
	const unsigned int tileSalt = decodePolyIdSalt(static_cast<btsGroundQueryPolyRef>(ref));
	if (tileIndex >= static_cast<unsigned int>(m_params.maxTiles))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryMeshTile* tile = &m_tiles[tileIndex];
	if (tile->salt != tileSalt || !tile->header)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	// Remove tile from hash lookup.
	const int h = computeTileHash(tile->header->x, tile->header->y, m_tileLutMask);
    btsGroundQueryMeshTile* prev = nullptr;
    btsGroundQueryMeshTile* cur = m_posLookup[h];
	while (cur)
	{
		if (cur == tile)
		{
			if (prev)
				prev->next = cur->next;
			else
				m_posLookup[h] = cur->next;
			break;
		}
		prev = cur;
		cur = cur->next;
	}

	// Remove connections to neighbour tiles.
	constexpr int maximumNeighbourTileCount = 32;
	btsGroundQueryMeshTile* neighbours[maximumNeighbourTileCount]{};
	int neighbourCount = 0;

	// Disconnect from other layers in current tile.
	neighbourCount = getTilesAt(
		tile->header->x, tile->header->y, neighbours, maximumNeighbourTileCount);
	for (int j = 0; j < neighbourCount; ++j)
	{
		if (neighbours[j] == tile) continue;
		unconnectLinks(neighbours[j], tile);
	}

	// Disconnect from neighbour tiles.
	for (int i = 0; i < 8; ++i)
	{
		neighbourCount = getNeighbourTilesAt(
			tile->header->x, tile->header->y, i, neighbours, maximumNeighbourTileCount);
		for (int j = 0; j < neighbourCount; ++j)
			unconnectLinks(neighbours[j], tile);
	}

	// Reset tile.
	if (tile->flags & BTS_GROUND_QUERY_TILE_FREE_DATA)
	{
		// Owns data
		btsGroundQueryFree(tile->data);
        tile->data = nullptr;
        tile->dataSize = 0;
		if (data)
            *data = nullptr;
        if (dataSize) *dataSize = 0;
	}
	else
	{
		if (data) *data = tile->data;
		if (dataSize) *dataSize = tile->dataSize;
	}

    tile->header = nullptr;
    tile->flags = 0;
	tile->linksFreeList = 0;
    tile->polys = nullptr;
    tile->verts = nullptr;
    tile->links = nullptr;
    tile->detailMeshes = nullptr;
    tile->detailVerts = nullptr;
    tile->detailTris = nullptr;
    tile->bvTree = nullptr;
    tile->offMeshCons = nullptr;

    // Update salt, salt should never be zero.
#ifdef BTS_GROUND_QUERY_POLYREF64
	tile->salt = (tile->salt + 1U) & ((1U << BTS_GROUND_QUERY_SALT_BITS) - 1U);
#else
	tile->salt = (tile->salt + 1U) & ((1U << m_saltBits) - 1U);
#endif
	if (tile->salt == 0U)
		++tile->salt;

	// Add to free list.
	tile->next = m_nextFree;
	m_nextFree = tile;

	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryTileRef btsGroundQueryNavMesh::getTileRef(const btsGroundQueryMeshTile* tile) const
{
	if (!tile) return 0;
	const unsigned int it = static_cast<unsigned int>(tile - m_tiles);
	return static_cast<btsGroundQueryTileRef>(encodePolyId(tile->salt, it, 0));
}

/// @par
///
/// Example use case:
/// @code
///
/// const btsGroundQueryPolyRef base = navmesh->getPolyRefBase(tile);
/// for (int i = 0; i < tile->header->polyCount; ++i)
/// {
///     const btsGroundQueryPoly* p = &tile->polys[i];
///     const btsGroundQueryPolyRef ref = base | (btsGroundQueryPolyRef)i;
///
///     // Use the reference to access the polygon data.
/// }
/// @endcode
btsGroundQueryPolyRef btsGroundQueryNavMesh::getPolyRefBase(const btsGroundQueryMeshTile* tile) const
{
	if (!tile) return 0;
	const unsigned int it = static_cast<unsigned int>(tile - m_tiles);
	return encodePolyId(tile->salt, it, 0);
}
