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

#include "ground_query_allocation.h"
#include "ground_query_mesh.h"
#include "ground_query_mesh_builder.h"
#include "ground_query_common.h"
#include "ground_query_status.h"

namespace
{
int computeTileHash(int x, int y, const int mask)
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
} // namespace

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
		tile->links[i].next = static_cast<unsigned int>(i + 1);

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
