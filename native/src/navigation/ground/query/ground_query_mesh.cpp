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
#include <stdio.h>
#include "ground_query_mesh.h"
#include "ground_query_mesh_connectivity.h"
#include "ground_query_node.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_allocation.h"
#include "ground_query_assertions.h"
#include <new>


inline int computeTileHash(int x, int y, const int mask)
{
	const unsigned int h1 = 0x8da6b343; // Large multiplicative constants;
	const unsigned int h2 = 0xd8163841; // here arbitrarily chosen primes
	unsigned int n = h1 * x + h2 * y;
	return static_cast<int>(n & mask);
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
	if (!mem) return 0;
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
	m_tileWidth(0),
	m_tileHeight(0),
	m_maxTiles(0),
	m_tileLutSize(0),
	m_tileLutMask(0),
	m_posLookup(0),
	m_nextFree(0),
	m_tiles(0)
{
#ifndef BTS_GROUND_QUERY_POLYREF64
	m_saltBits = 0;
	m_tileBits = 0;
	m_polyBits = 0;
#endif
	memset(&m_params, 0, sizeof(btsGroundQueryNavMeshParams));
	m_orig[0] = 0;
	m_orig[1] = 0;
	m_orig[2] = 0;
}

btsGroundQueryNavMesh::~btsGroundQueryNavMesh()
{
	for (int i = 0; i < m_maxTiles; ++i)
	{
		if (m_tiles[i].flags & BTS_GROUND_QUERY_TILE_FREE_DATA)
		{
			btsGroundQueryFree(m_tiles[i].data);
			m_tiles[i].data = 0;
			m_tiles[i].dataSize = 0;
		}
	}
	btsGroundQueryFree(m_posLookup);
	btsGroundQueryFree(m_tiles);
}
		
btsGroundQueryStatus btsGroundQueryNavMesh::init(const btsGroundQueryNavMeshParams* params)
{
	memcpy(&m_params, params, sizeof(btsGroundQueryNavMeshParams));
	btsGroundQueryVcopy(m_orig, params->orig);
	m_tileWidth = params->tileWidth;
	m_tileHeight = params->tileHeight;
	
	// Init tiles
	m_maxTiles = params->maxTiles;
	m_tileLutSize = btsGroundQueryNextPow2(params->maxTiles/4);
	if (!m_tileLutSize) m_tileLutSize = 1;
	m_tileLutMask = m_tileLutSize-1;
	
	m_tiles = static_cast<btsGroundQueryMeshTile*>(btsGroundQueryAlloc(sizeof(btsGroundQueryMeshTile)*m_maxTiles, BTS_GROUND_QUERY_ALLOC_PERM));
	if (!m_tiles)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	m_posLookup = static_cast<btsGroundQueryMeshTile**>(btsGroundQueryAlloc(sizeof(btsGroundQueryMeshTile*)*m_tileLutSize, BTS_GROUND_QUERY_ALLOC_PERM));
	if (!m_posLookup)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
	memset(m_tiles, 0, sizeof(btsGroundQueryMeshTile)*m_maxTiles);
	memset(m_posLookup, 0, sizeof(btsGroundQueryMeshTile*)*m_tileLutSize);
	m_nextFree = 0;
	for (int i = m_maxTiles-1; i >= 0; --i)
	{
		m_tiles[i].salt = 1;
		m_tiles[i].next = m_nextFree;
		m_nextFree = &m_tiles[i];
	}
	
	// Init ID generator values.
#ifndef BTS_GROUND_QUERY_POLYREF64
	m_tileBits = btsGroundQueryIlog2(btsGroundQueryNextPow2(static_cast<unsigned int>(params->maxTiles)));
	m_polyBits = btsGroundQueryIlog2(btsGroundQueryNextPow2(static_cast<unsigned int>(params->maxPolys)));

    // Ensure that the bits of poly ref do not overflow.
    btsGroundQueryAssert(m_tileBits + m_polyBits <= 31);

	// Only allow 31 salt bits, since the salt mask is calculated using 32bit uint and it will overflow.
	m_saltBits = btsGroundQueryMin(static_cast<unsigned int>(31), 32 - m_tileBits - m_polyBits);

	if (m_saltBits < 10)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
#endif
	
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::init(unsigned char* data, const int dataSize, const int flags)
{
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

	return addTile(data, dataSize, flags, 0, 0);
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
	
	float amin[2], amax[2];
	if (!btsGroundQueryCalculateSlabEndPoints(va, vb, amin, amax, side))
		return 0;
	const float apos = btsGroundQueryGetSlabCoordinate(va, side);

	// Remove links pointing to 'side' and compact the links array. 
	float bmin[2], bmax[2];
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
			
			const float* vc = &tile->verts[poly->verts[j]*3];
			const float* vd = &tile->verts[poly->verts[(j+1) % nv]*3];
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
				conarea[n*2+0] = btsGroundQueryMax(amin[0], bmin[0]);
				conarea[n*2+1] = btsGroundQueryMin(amax[0], bmax[0]);
				con[n] = base | static_cast<btsGroundQueryPolyRef>(i);
				n++;
			}
			break;
		}
	}
	return n;
}

void btsGroundQueryNavMesh::unconnectLinks(btsGroundQueryMeshTile* tile, btsGroundQueryMeshTile* target)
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
			const float* va = &tile->verts[poly->verts[j]*3];
			const float* vb = &tile->verts[poly->verts[(j+1) % nv]*3];
			btsGroundQueryPolyRef nei[4];
			float neia[4*2];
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
						float tmin = (neia[k*2+0]-va[2]) / (vb[2]-va[2]);
						float tmax = (neia[k*2+1]-va[2]) / (vb[2]-va[2]);
						if (tmin > tmax)
							btsGroundQuerySwap(tmin,tmax);
						link->bmin = static_cast<unsigned char>(roundf(btsGroundQueryClamp(tmin, 0.0f, 1.0f)*255.0f));
						link->bmax = static_cast<unsigned char>(roundf(btsGroundQueryClamp(tmax, 0.0f, 1.0f)*255.0f));
					}
					else if (dir == 2 || dir == 6)
					{
						float tmin = (neia[k*2+0]-va[0]) / (vb[0]-va[0]);
						float tmax = (neia[k*2+1]-va[0]) / (vb[0]-va[0]);
						if (tmin > tmax)
							btsGroundQuerySwap(tmin,tmax);
						link->bmin = static_cast<unsigned char>(roundf(btsGroundQueryClamp(tmin, 0.0f, 1.0f)*255.0f));
						link->bmax = static_cast<unsigned char>(roundf(btsGroundQueryClamp(tmax, 0.0f, 1.0f)*255.0f));
					}
				}
			}
		}
	}
}

void btsGroundQueryNavMesh::connectExtOffMeshLinks(btsGroundQueryMeshTile* tile, btsGroundQueryMeshTile* target, int side)
{
	if (!tile) return;
	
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
		float nearestPt[3];
		btsGroundQueryPolyRef ref = findNearestPolyInTile(tile, p, halfExtents, nearestPt);
		if (!ref)
			continue;
		// findNearestPoly may return too optimistic results, further check to make sure. 
		if (btsGroundQuerySqr(nearestPt[0]-p[0])+btsGroundQuerySqr(nearestPt[2]-p[2]) > btsGroundQuerySqr(targetCon->rad))
			continue;
		// Make sure the location is on current mesh.
		float* v = &target->verts[targetPoly->verts[1]*3];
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

void btsGroundQueryNavMesh::connectIntLinks(btsGroundQueryMeshTile* tile)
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
		float nearestPt[3];
		btsGroundQueryPolyRef ref = findNearestPolyInTile(tile, p, halfExtents, nearestPt);
		if (!ref) continue;
		// findNearestPoly may return too optimistic results, further check to make sure. 
		if (btsGroundQuerySqr(nearestPt[0]-p[0])+btsGroundQuerySqr(nearestPt[2]-p[2]) > btsGroundQuerySqr(con->rad))
			continue;
		// Make sure the location is on current mesh.
		float* v = &tile->verts[poly->verts[0]*3];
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
	float tmin = 0;
	const float* pmin = 0;
	const float* pmax = 0;

	for (int i = 0; i < pd->triCount; i++)
	{
		const unsigned char* tris = &tile->detailTris[(pd->triBase + i) * 4];
		const int ANY_BOUNDARY_EDGE =
			(BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY << 0) | (BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY << 2) | (BTS_GROUND_QUERY_DETAIL_EDGE_BOUNDARY << 4);
		if (onlyBoundary && (tris[3] & ANY_BOUNDARY_EDGE) == 0)
		{
			continue;
		}

		const float* v[3];
		for (int j = 0; j < 3; ++j)
		{
			if (tris[j] < poly->vertCount)
			{
				v[j] = &tile->verts[poly->verts[tris[j]] * 3];
			}
			else
			{
				v[j] = &tile->detailVerts[(pd->vertBase + (tris[j] - poly->vertCount)) * 3];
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

			float t;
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
	
	float verts[BTS_GROUND_QUERY_VERTS_PER_POLYGON*3];
	const int nv = poly->vertCount;
	for (int i = 0; i < nv; ++i)
		btsGroundQueryVcopy(&verts[i*3], &tile->verts[poly->verts[i]*3]);
	
	if (!btsGroundQueryPointInPolygon(pos, verts, nv))
		return false;

	if (!height)
		return true;
	
	// Find height at the location.
	for (int j = 0; j < pd->triCount; ++j)
	{
		const unsigned char* t = &tile->detailTris[(pd->triBase+j)*4];
		const float* v[3];
		for (int k = 0; k < 3; ++k)
		{
			if (t[k] < poly->vertCount)
				v[k] = &tile->verts[poly->verts[t[k]]*3];
			else
				v[k] = &tile->detailVerts[(pd->vertBase+(t[k]-poly->vertCount))*3];
		}
		float h;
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
	float closest[3];
	closestPointOnDetailEdges(tile, poly, pos, closest, false);
	*height = closest[1];
	return true;
}

void btsGroundQueryNavMesh::closestPointOnPoly(btsGroundQueryPolyRef ref, const float* pos, float* closest, bool* posOverPoly) const
{
	const btsGroundQueryMeshTile* tile = 0;
	const btsGroundQueryPoly* poly = 0;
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
		const float* v0 = &tile->verts[poly->verts[0]*3];
		const float* v1 = &tile->verts[poly->verts[1]*3];
		float t;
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
	float bmin[3], bmax[3];
	btsGroundQueryVsub(bmin, center, halfExtents);
	btsGroundQueryVadd(bmax, center, halfExtents);
	
	// Get nearby polygons from proximity grid.
	btsGroundQueryPolyRef polys[128];
	int polyCount = queryPolygonsInTile(tile, bmin, bmax, polys, 128);
	
	// Find nearest polygon amongst the nearby polygons.
	btsGroundQueryPolyRef nearest = 0;
	float nearestDistanceSqr = FLT_MAX;
	for (int i = 0; i < polyCount; ++i)
	{
		btsGroundQueryPolyRef ref = polys[i];
		float closestPtPoly[3];
		float diff[3];
		bool posOverPoly = false;
		float d;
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
		btsGroundQueryPolyRef base = getPolyRefBase(tile);
		int n = 0;
		while (node < end)
		{
			const bool overlap = btsGroundQueryOverlapQuantBounds(bmin, bmax, node->bmin, node->bmax);
			const bool isLeafNode = node->i >= 0;
			
			if (isLeafNode && overlap)
			{
				if (n < maxPolys)
					polys[n++] = base | static_cast<btsGroundQueryPolyRef>(node->i);
			}
			
			if (overlap || isLeafNode)
				node++;
			else
			{
				const int escapeIndex = -node->i;
				node += escapeIndex;
			}
		}
		
		return n;
	}
	else
	{
		float bmin[3], bmax[3];
		int n = 0;
		btsGroundQueryPolyRef base = getPolyRefBase(tile);
		for (int i = 0; i < tile->header->polyCount; ++i)
		{
			btsGroundQueryPoly* p = &tile->polys[i];
			// Do not return off-mesh connection polygons.
			if (p->getType() == BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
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
			if (btsGroundQueryOverlapBounds(qmin,qmax, bmin,bmax))
			{
				if (n < maxPolys)
					polys[n++] = base | static_cast<btsGroundQueryPolyRef>(i);
			}
		}
		return n;
	}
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
	// Make sure the data is in right format.
	btsGroundQueryMeshHeader* header = reinterpret_cast<btsGroundQueryMeshHeader*>(data);
	if (header->magic != BTS_GROUND_QUERY_NAVMESH_MAGIC)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_MAGIC;
	if (header->version != BTS_GROUND_QUERY_NAVMESH_VERSION)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_VERSION;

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
	btsGroundQueryMeshTile* tile = 0;
	if (!lastRef)
	{
		if (m_nextFree)
		{
			tile = m_nextFree;
			m_nextFree = tile->next;
			tile->next = 0;
		}
	}
	else
	{
		// Try to relocate the tile to specific index with same salt.
		int tileIndex = static_cast<int>(decodePolyIdTile(static_cast<btsGroundQueryPolyRef>(lastRef)));
		if (tileIndex >= m_maxTiles)
			return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_OUT_OF_MEMORY;
		// Try to find the specific tile id from the free list.
		btsGroundQueryMeshTile* target = &m_tiles[tileIndex];
		btsGroundQueryMeshTile* prev = 0;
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
	int h = computeTileHash(header->x, header->y, m_tileLutMask);
	tile->next = m_posLookup[h];
	m_posLookup[h] = tile;
	
	// Patch header pointers.
	const int headerSize = btsGroundQueryAlign4(sizeof(btsGroundQueryMeshHeader));
	const int vertsSize = btsGroundQueryAlign4(sizeof(float)*3*header->vertCount);
	const int polysSize = btsGroundQueryAlign4(sizeof(btsGroundQueryPoly)*header->polyCount);
	const int linksSize = btsGroundQueryAlign4(sizeof(btsGroundQueryLink)*(header->maxLinkCount));
	const int detailMeshesSize = btsGroundQueryAlign4(sizeof(btsGroundQueryPolyDetail)*header->detailMeshCount);
	const int detailVertsSize = btsGroundQueryAlign4(sizeof(float)*3*header->detailVertCount);
	const int detailTrisSize = btsGroundQueryAlign4(sizeof(unsigned char)*4*header->detailTriCount);
	const int bvtreeSize = btsGroundQueryAlign4(sizeof(btsGroundQueryBVNode)*header->bvNodeCount);
	const int offMeshLinksSize = btsGroundQueryAlign4(sizeof(btsGroundQueryOffMeshConnection)*header->offMeshConCount);
	
	unsigned char* d = data + headerSize;
	tile->verts = btsGroundQueryGetThenAdvanceBufferPointer<float>(d, vertsSize);
	tile->polys = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPoly>(d, polysSize);
	tile->links = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryLink>(d, linksSize);
	tile->detailMeshes = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPolyDetail>(d, detailMeshesSize);
	tile->detailVerts = btsGroundQueryGetThenAdvanceBufferPointer<float>(d, detailVertsSize);
	tile->detailTris = btsGroundQueryGetThenAdvanceBufferPointer<unsigned char>(d, detailTrisSize);
	tile->bvTree = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryBVNode>(d, bvtreeSize);
	tile->offMeshCons = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryOffMeshConnection>(d, offMeshLinksSize);

	// If there are no items in the bvtree, reset the tree pointer.
	if (!bvtreeSize)
		tile->bvTree = 0;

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
	static const int MAX_NEIS = 32;
	btsGroundQueryMeshTile* neis[MAX_NEIS];
	int nneis;
	
	// Connect with layers in current tile.
	nneis = getTilesAt(header->x, header->y, neis, MAX_NEIS);
	for (int j = 0; j < nneis; ++j)
	{
		if (neis[j] == tile)
			continue;
	
		connectExtLinks(tile, neis[j], -1);
		connectExtLinks(neis[j], tile, -1);
		connectExtOffMeshLinks(tile, neis[j], -1);
		connectExtOffMeshLinks(neis[j], tile, -1);
	}
	
	// Connect with neighbour tiles.
	for (int i = 0; i < 8; ++i)
	{
		nneis = getNeighbourTilesAt(header->x, header->y, i, neis, MAX_NEIS);
		for (int j = 0; j < nneis; ++j)
		{
			connectExtLinks(tile, neis[j], i);
			connectExtLinks(neis[j], tile, btsGroundQueryOppositeTile(i));
			connectExtOffMeshLinks(tile, neis[j], i);
			connectExtOffMeshLinks(neis[j], tile, btsGroundQueryOppositeTile(i));
		}
	}
	
	if (result)
		*result = getTileRef(tile);
	
	return BTS_GROUND_QUERY_SUCCESS;
}

const btsGroundQueryMeshTile* btsGroundQueryNavMesh::getTileAt(const int x, const int y, const int layer) const
{
	// Find tile based on hash.
	int h = computeTileHash(x,y,m_tileLutMask);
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
	return 0;
}

int btsGroundQueryNavMesh::getNeighbourTilesAt(const int x, const int y, const int side, btsGroundQueryMeshTile** tiles, const int maxTiles) const
{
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
	};

	return getTilesAt(nx, ny, tiles, maxTiles);
}

int btsGroundQueryNavMesh::getTilesAt(const int x, const int y, btsGroundQueryMeshTile** tiles, const int maxTiles) const
{
	int n = 0;
	
	// Find tile based on hash.
	int h = computeTileHash(x,y,m_tileLutMask);
	btsGroundQueryMeshTile* tile = m_posLookup[h];
	while (tile)
	{
		if (tile->header &&
			tile->header->x == x &&
			tile->header->y == y)
		{
			if (n < maxTiles)
				tiles[n++] = tile;
		}
		tile = tile->next;
	}
	
	return n;
}

/// @par
///
/// This function will not fail if the tiles array is too small to hold the
/// entire result set.  It will simply fill the array to capacity.
int btsGroundQueryNavMesh::getTilesAt(const int x, const int y, btsGroundQueryMeshTile const** tiles, const int maxTiles) const
{
	int n = 0;
	
	// Find tile based on hash.
	int h = computeTileHash(x,y,m_tileLutMask);
	btsGroundQueryMeshTile* tile = m_posLookup[h];
	while (tile)
	{
		if (tile->header &&
			tile->header->x == x &&
			tile->header->y == y)
		{
			if (n < maxTiles)
				tiles[n++] = tile;
		}
		tile = tile->next;
	}
	
	return n;
}


btsGroundQueryTileRef btsGroundQueryNavMesh::getTileRefAt(const int x, const int y, const int layer) const
{
	// Find tile based on hash.
	int h = computeTileHash(x,y,m_tileLutMask);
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
		return 0;
	unsigned int tileIndex = decodePolyIdTile(static_cast<btsGroundQueryPolyRef>(ref));
	unsigned int tileSalt = decodePolyIdSalt(static_cast<btsGroundQueryPolyRef>(ref));
	if (static_cast<int>(tileIndex) >= m_maxTiles)
		return 0;
	const btsGroundQueryMeshTile* tile = &m_tiles[tileIndex];
	if (tile->salt != tileSalt)
		return 0;
	return tile;
}

int btsGroundQueryNavMesh::getMaxTiles() const
{
	return m_maxTiles;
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
	*tx = static_cast<int>(floorf((pos[0]-m_orig[0]) / m_tileWidth));
	*ty = static_cast<int>(floorf((pos[2]-m_orig[2]) / m_tileHeight));
}

btsGroundQueryStatus btsGroundQueryNavMesh::getTileAndPolyByRef(const btsGroundQueryPolyRef ref, const btsGroundQueryMeshTile** tile, const btsGroundQueryPoly** poly) const
{
	if (!ref) return BTS_GROUND_QUERY_FAILURE;
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (ip >= static_cast<unsigned int>(m_tiles[it].header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	*tile = &m_tiles[it];
	*poly = &m_tiles[it].polys[ip];
	return BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// @warning Only use this function if it is known that the provided polygon
/// reference is valid. This function is faster than #getTileAndPolyByRef, but
/// it does not validate the reference.
void btsGroundQueryNavMesh::getTileAndPolyByRefUnsafe(const btsGroundQueryPolyRef ref, const btsGroundQueryMeshTile** tile, const btsGroundQueryPoly** poly) const
{
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	*tile = &m_tiles[it];
	*poly = &m_tiles[it].polys[ip];
}

bool btsGroundQueryNavMesh::isValidPolyRef(btsGroundQueryPolyRef ref) const
{
	if (!ref) return false;
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return false;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return false;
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
	unsigned int tileIndex = decodePolyIdTile(static_cast<btsGroundQueryPolyRef>(ref));
	unsigned int tileSalt = decodePolyIdSalt(static_cast<btsGroundQueryPolyRef>(ref));
	if (static_cast<int>(tileIndex) >= m_maxTiles)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryMeshTile* tile = &m_tiles[tileIndex];
	if (tile->salt != tileSalt)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	
	// Remove tile from hash lookup.
	int h = computeTileHash(tile->header->x,tile->header->y,m_tileLutMask);
	btsGroundQueryMeshTile* prev = 0;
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
	static const int MAX_NEIS = 32;
	btsGroundQueryMeshTile* neis[MAX_NEIS];
	int nneis;
	
	// Disconnect from other layers in current tile.
	nneis = getTilesAt(tile->header->x, tile->header->y, neis, MAX_NEIS);
	for (int j = 0; j < nneis; ++j)
	{
		if (neis[j] == tile) continue;
		unconnectLinks(neis[j], tile);
	}
	
	// Disconnect from neighbour tiles.
	for (int i = 0; i < 8; ++i)
	{
		nneis = getNeighbourTilesAt(tile->header->x, tile->header->y, i, neis, MAX_NEIS);
		for (int j = 0; j < nneis; ++j)
			unconnectLinks(neis[j], tile);
	}
		
	// Reset tile.
	if (tile->flags & BTS_GROUND_QUERY_TILE_FREE_DATA)
	{
		// Owns data
		btsGroundQueryFree(tile->data);
		tile->data = 0;
		tile->dataSize = 0;
		if (data) *data = 0;
		if (dataSize) *dataSize = 0;
	}
	else
	{
		if (data) *data = tile->data;
		if (dataSize) *dataSize = tile->dataSize;
	}

	tile->header = 0;
	tile->flags = 0;
	tile->linksFreeList = 0;
	tile->polys = 0;
	tile->verts = 0;
	tile->links = 0;
	tile->detailMeshes = 0;
	tile->detailVerts = 0;
	tile->detailTris = 0;
	tile->bvTree = 0;
	tile->offMeshCons = 0;

	// Update salt, salt should never be zero.
#ifdef BTS_GROUND_QUERY_POLYREF64
	tile->salt = (tile->salt+1) & ((1<<BTS_GROUND_QUERY_SALT_BITS)-1);
#else
	tile->salt = (tile->salt+1) & ((1<<m_saltBits)-1);
#endif
	if (tile->salt == 0)
		tile->salt++;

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

struct btsGroundQueryTileState
{
	int magic;								// Magic number, used to identify the data.
	int version;							// Data version number.
	btsGroundQueryTileRef ref;							// Tile ref at the time of storing the data.
};

struct btsGroundQueryPolyState
{
	unsigned short flags;						// Flags (see btsGroundQueryPolyFlags).
	unsigned char area;							// Area ID of the polygon.
};

///  @see #storeTileState
int btsGroundQueryNavMesh::getTileStateSize(const btsGroundQueryMeshTile* tile) const
{
	if (!tile) return 0;
	const int headerSize = btsGroundQueryAlign4(sizeof(btsGroundQueryTileState));
	const int polyStateSize = btsGroundQueryAlign4(sizeof(btsGroundQueryPolyState) * tile->header->polyCount);
	return headerSize + polyStateSize;
}

/// @par
///
/// Tile state includes non-structural data such as polygon flags, area ids, etc.
/// @note The state data is only valid until the tile reference changes.
/// @see #getTileStateSize, #restoreTileState
btsGroundQueryStatus btsGroundQueryNavMesh::storeTileState(const btsGroundQueryMeshTile* tile, unsigned char* data, const int maxDataSize) const
{
	// Make sure there is enough space to store the state.
	const int sizeReq = getTileStateSize(tile);
	if (maxDataSize < sizeReq)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_BUFFER_TOO_SMALL;
		
	btsGroundQueryTileState* tileState = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryTileState>(data, btsGroundQueryAlign4(sizeof(btsGroundQueryTileState)));
	btsGroundQueryPolyState* polyStates = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPolyState>(data, btsGroundQueryAlign4(sizeof(btsGroundQueryPolyState) * tile->header->polyCount));
	
	// Store tile state.
	tileState->magic = BTS_GROUND_QUERY_NAVMESH_STATE_MAGIC;
	tileState->version = BTS_GROUND_QUERY_NAVMESH_STATE_VERSION;
	tileState->ref = getTileRef(tile);
	
	// Store per poly state.
	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		const btsGroundQueryPoly* p = &tile->polys[i];
		btsGroundQueryPolyState* s = &polyStates[i];
		s->flags = p->flags;
		s->area = p->getArea();
	}
	
	return BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// Tile state includes non-structural data such as polygon flags, area ids, etc.
/// @note This function does not impact the tile's #btsGroundQueryTileRef and #btsGroundQueryPolyRef's.
/// @see #storeTileState
btsGroundQueryStatus btsGroundQueryNavMesh::restoreTileState(btsGroundQueryMeshTile* tile, const unsigned char* data, const int maxDataSize)
{
	// Make sure there is enough space to store the state.
	const int sizeReq = getTileStateSize(tile);
	if (maxDataSize < sizeReq)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	
	const btsGroundQueryTileState* tileState = btsGroundQueryGetThenAdvanceBufferPointer<const btsGroundQueryTileState>(data, btsGroundQueryAlign4(sizeof(btsGroundQueryTileState)));
	const btsGroundQueryPolyState* polyStates = btsGroundQueryGetThenAdvanceBufferPointer<const btsGroundQueryPolyState>(data, btsGroundQueryAlign4(sizeof(btsGroundQueryPolyState) * tile->header->polyCount));
	
	// Check that the restore is possible.
	if (tileState->magic != BTS_GROUND_QUERY_NAVMESH_STATE_MAGIC)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_MAGIC;
	if (tileState->version != BTS_GROUND_QUERY_NAVMESH_STATE_VERSION)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_VERSION;
	if (tileState->ref != getTileRef(tile))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	
	// Restore per poly state.
	for (int i = 0; i < tile->header->polyCount; ++i)
	{
		btsGroundQueryPoly* p = &tile->polys[i];
		const btsGroundQueryPolyState* s = &polyStates[i];
		p->flags = s->flags;
		p->setArea(s->area);
	}
	
	return BTS_GROUND_QUERY_SUCCESS;
}

/// @par
///
/// Off-mesh connections are stored in the navigation mesh as special 2-vertex 
/// polygons with a single edge. At least one of the vertices is expected to be 
/// inside a normal polygon. So an off-mesh connection is "entered" from a 
/// normal polygon at one of its endpoints. This is the polygon identified by 
/// the prevRef parameter.
btsGroundQueryStatus btsGroundQueryNavMesh::getOffMeshConnectionPolyEndPoints(btsGroundQueryPolyRef prevRef, btsGroundQueryPolyRef polyRef, float* startPos, float* endPos) const
{
	unsigned int salt, it, ip;

	if (!polyRef)
		return BTS_GROUND_QUERY_FAILURE;
	
	// Get current polygon
	decodePolyId(polyRef, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryMeshTile* tile = &m_tiles[it];
	if (ip >= static_cast<unsigned int>(tile->header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryPoly* poly = &tile->polys[ip];

	// Make sure that the current poly is indeed off-mesh link.
	if (poly->getType() != BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
		return BTS_GROUND_QUERY_FAILURE;

	// Figure out which way to hand out the vertices.
	int idx0 = 0, idx1 = 1;
	
	// Find link that points to first vertex.
	for (unsigned int i = poly->firstLink; i != BTS_GROUND_QUERY_NULL_LINK; i = tile->links[i].next)
	{
		if (tile->links[i].edge == 0)
		{
			if (tile->links[i].ref != prevRef)
			{
				idx0 = 1;
				idx1 = 0;
			}
			break;
		}
	}
	
	btsGroundQueryVcopy(startPos, &tile->verts[poly->verts[idx0]*3]);
	btsGroundQueryVcopy(endPos, &tile->verts[poly->verts[idx1]*3]);

	return BTS_GROUND_QUERY_SUCCESS;
}


const btsGroundQueryOffMeshConnection* btsGroundQueryNavMesh::getOffMeshConnectionByRef(btsGroundQueryPolyRef ref) const
{
	unsigned int salt, it, ip;
	
	if (!ref)
		return 0;
	
	// Get current polygon
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return 0;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return 0;
	const btsGroundQueryMeshTile* tile = &m_tiles[it];
	if (ip >= static_cast<unsigned int>(tile->header->polyCount)) return 0;
	const btsGroundQueryPoly* poly = &tile->polys[ip];
	
	// Make sure that the current poly is indeed off-mesh link.
	if (poly->getType() != BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
		return 0;

	const unsigned int idx =  ip - tile->header->offMeshBase;
	btsGroundQueryAssert(idx < (unsigned int)tile->header->offMeshConCount);
	return &tile->offMeshCons[idx];
}


btsGroundQueryStatus btsGroundQueryNavMesh::setPolyFlags(btsGroundQueryPolyRef ref, unsigned short flags)
{
	if (!ref) return BTS_GROUND_QUERY_FAILURE;
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryMeshTile* tile = &m_tiles[it];
	if (ip >= static_cast<unsigned int>(tile->header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryPoly* poly = &tile->polys[ip];
	
	// Change flags.
	poly->flags = flags;
	
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::getPolyFlags(btsGroundQueryPolyRef ref, unsigned short* resultFlags) const
{
	if (!ref) return BTS_GROUND_QUERY_FAILURE;
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryMeshTile* tile = &m_tiles[it];
	if (ip >= static_cast<unsigned int>(tile->header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryPoly* poly = &tile->polys[ip];

	*resultFlags = poly->flags;
	
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::setPolyArea(btsGroundQueryPolyRef ref, unsigned char area)
{
	if (!ref) return BTS_GROUND_QUERY_FAILURE;
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryMeshTile* tile = &m_tiles[it];
	if (ip >= static_cast<unsigned int>(tile->header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryPoly* poly = &tile->polys[ip];
	
	poly->setArea(area);
	
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::getPolyArea(btsGroundQueryPolyRef ref, unsigned char* resultArea) const
{
	if (!ref) return BTS_GROUND_QUERY_FAILURE;
	unsigned int salt, it, ip;
	decodePolyId(ref, salt, it, ip);
	if (it >= static_cast<unsigned int>(m_maxTiles)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (m_tiles[it].salt != salt || m_tiles[it].header == 0) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryMeshTile* tile = &m_tiles[it];
	if (ip >= static_cast<unsigned int>(tile->header->polyCount)) return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryPoly* poly = &tile->polys[ip];
	
	*resultArea = poly->getArea();
	
	return BTS_GROUND_QUERY_SUCCESS;
}
