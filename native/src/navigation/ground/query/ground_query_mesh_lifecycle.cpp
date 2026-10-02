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
#include <new>

#include "ground_query_allocation.h"
#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include "ground_query_status.h"

std::size_t rgnGroundQueryNavMesh::retainedBytes() const noexcept
{
    std::size_t bytes = sizeof(*this);
    if (m_posLookup)
        bytes += sizeof(*m_posLookup) * static_cast<std::size_t>(m_tileLutSize);
    if (m_tiles)
    {
        bytes += sizeof(*m_tiles) * static_cast<std::size_t>(m_params.maxTiles);
        for (int index = 0; index < m_params.maxTiles; ++index)
        {
            const auto& tile = m_tiles[index];
            if (tile.data && (tile.flags & RGN_GROUND_QUERY_TILE_FREE_DATA) != 0)
                bytes += static_cast<std::size_t>(tile.dataSize);
        }
    }
    return bytes;
}

rgnGroundQueryNavMesh* rgnGroundQueryAllocNavMesh()
{
	void* mem = rgnGroundQueryAlloc(sizeof(rgnGroundQueryNavMesh), RGN_GROUND_QUERY_ALLOC_PERM);
	if (!mem)
        return nullptr;
    return new(mem) rgnGroundQueryNavMesh;
}

/// @par
///
/// This function will only free the memory for tiles with the #RGN_GROUND_QUERY_TILE_FREE_DATA
/// flag set.
void rgnGroundQueryFreeNavMesh(rgnGroundQueryNavMesh* navmesh)
{
	if (!navmesh) return;
	navmesh->~rgnGroundQueryNavMesh();
	rgnGroundQueryFree(navmesh);
}

//////////////////////////////////////////////////////////////////////////////////////////

/**
@class rgnGroundQueryNavMesh

The navigation mesh consists of one or more tiles defining three primary types of structural data:

A polygon mesh which defines most of the navigation graph. (See rgnGroundBuildPolyMesh for its structure.)
A detail mesh used for determining surface height on the polygon mesh. (See rgnGroundBuildPolyMeshDetail for its structure.)
Off-mesh connections, which define custom point-to-point edges within the navigation graph.

The general build process is as follows:

-# Create rgnGroundBuildPolyMesh and rgnGroundBuildPolyMeshDetail data using the RGN Ground Builder build pipeline.
-# Optionally, create off-mesh connection data.
-# Combine the source data into a rgnGroundQueryNavMeshCreateParams structure.
-# Create a tile data array using rgnGroundQueryCreateNavMeshData().
-# Allocate at rgnGroundQueryNavMesh object and initialize it. (For single tile navigation meshes,
   the tile data is loaded during this step.)
-# For multi-tile navigation meshes, load the tile data using rgnGroundQueryNavMesh::addTile().

Notes:

- This class is usually used in conjunction with the rgnGroundQueryNavMeshQuery class for pathfinding.
- Technically, all navigation meshes are tiled. A 'solo' mesh is simply a navigation mesh initialized
  to have only a single tile.
- This class does not implement any asynchronous methods. So the ::rgnGroundQueryStatus result of all methods will
  always contain either a success or failure flag.

@see rgnGroundQueryNavMeshQuery, rgnGroundQueryCreateNavMeshData, rgnGroundQueryNavMeshCreateParams, #rgnGroundQueryAllocNavMesh, #rgnGroundQueryFreeNavMesh
*/

rgnGroundQueryNavMesh::rgnGroundQueryNavMesh() :
	m_params{},
	m_tileLutSize(0),
	m_tileLutMask(0),
	m_posLookup(nullptr),
	m_nextFree(nullptr),
	m_tiles(nullptr)
#ifndef RGN_GROUND_QUERY_POLYREF64
	, m_saltBits(0)
	, m_tileBits(0)
	, m_polyBits(0)
#endif
{
}

rgnGroundQueryNavMesh::~rgnGroundQueryNavMesh()
{
	for (int i = 0; i < m_params.maxTiles; ++i)
	{
		if (m_tiles[i].flags & RGN_GROUND_QUERY_TILE_FREE_DATA)
		{
			rgnGroundQueryFree(m_tiles[i].data);
            m_tiles[i].data = nullptr;
            m_tiles[i].dataSize = 0;
		}
	}
	rgnGroundQueryFree(static_cast<void*>(m_posLookup));
	rgnGroundQueryFree(m_tiles);
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::init(const rgnGroundQueryNavMeshParams* params)
{
	if (!params || params->maxTiles <= 0 || params->maxPolys <= 0
		|| !(params->tileWidth > 0.0F) || !(params->tileHeight > 0.0F)
		|| m_tiles || m_posLookup)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	const unsigned int tileLookupSize =
		rgnGroundQueryNextPow2(static_cast<unsigned int>(params->maxTiles / 4));
	const int newTileLookupSize = tileLookupSize == 0U ? 1 : static_cast<int>(tileLookupSize);

#ifndef RGN_GROUND_QUERY_POLYREF64
	const unsigned int newTileBits =
		rgnGroundQueryIlog2(rgnGroundQueryNextPow2(static_cast<unsigned int>(params->maxTiles)));
	const unsigned int newPolyBits =
		rgnGroundQueryIlog2(rgnGroundQueryNextPow2(static_cast<unsigned int>(params->maxPolys)));
	if (newTileBits + newPolyBits > 31U)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	const unsigned int newSaltBits = rgnGroundQueryMin(31U, 32U - newTileBits - newPolyBits);
	if (newSaltBits < 10U)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
#endif

	const size_t tileBytes = sizeof(rgnGroundQueryMeshTile)
		* static_cast<size_t>(params->maxTiles);
	const size_t lookupBytes = sizeof(rgnGroundQueryMeshTile*)
		* static_cast<size_t>(newTileLookupSize);
	auto* newTiles = static_cast<rgnGroundQueryMeshTile*>(
		rgnGroundQueryAlloc(tileBytes, RGN_GROUND_QUERY_ALLOC_PERM));
	if (!newTiles)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_MEMORY;
	auto** newPositionLookup = static_cast<rgnGroundQueryMeshTile**>(
		rgnGroundQueryAlloc(lookupBytes, RGN_GROUND_QUERY_ALLOC_PERM));
	if (!newPositionLookup)
	{
		rgnGroundQueryFree(newTiles);
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_OUT_OF_MEMORY;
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
#ifndef RGN_GROUND_QUERY_POLYREF64
	m_tileBits = newTileBits;
	m_polyBits = newPolyBits;
	m_saltBits = newSaltBits;
#endif

	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::init(unsigned char* data, const int dataSize, const int flags)
{
	if (!data || dataSize < static_cast<int>(sizeof(rgnGroundQueryMeshHeader)))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	// Make sure the data is in right format.
	rgnGroundQueryMeshHeader* header = reinterpret_cast<rgnGroundQueryMeshHeader*>(data);
	if (header->magic != RGN_GROUND_QUERY_NAVMESH_MAGIC)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_WRONG_MAGIC;
	if (header->version != RGN_GROUND_QUERY_NAVMESH_VERSION)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_WRONG_VERSION;

	rgnGroundQueryNavMeshParams params;
	rgnGroundQueryVcopy(params.orig, header->bmin);
	params.tileWidth = header->bmax[0] - header->bmin[0];
	params.tileHeight = header->bmax[2] - header->bmin[2];
	params.maxTiles = 1;
	params.maxPolys = header->polyCount;

	rgnGroundQueryStatus status = init(&params);
	if (rgnGroundQueryStatusFailed(status))
		return status;

    return addTile(data, dataSize, flags, 0, nullptr);
}

/// @par
///
/// @note The parameters are created automatically when the single tile
/// initialization is performed.
const rgnGroundQueryNavMeshParams* rgnGroundQueryNavMesh::getParams() const
{
	return &m_params;
}

//////////////////////////////////////////////////////////////////////////////////////////
