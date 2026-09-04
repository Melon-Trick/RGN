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
#include <climits>
#include <cstddef>

#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include "ground_query_status.h"

namespace
{
struct btsGroundQueryTileState
{
	int magic;
	int version;
	btsGroundQueryTileRef ref;
};

struct btsGroundQueryPolyState
{
	unsigned short flags;
	unsigned char area;
};

struct TileStateLayout
{
	std::size_t headerSize;
	std::size_t polygonStatesSize;
	int totalSize;
};

constexpr std::size_t align4(const std::size_t value)
{
	return (value + 3U) & ~std::size_t{3U};
}

bool calculateTileStateLayout(const btsGroundQueryMeshTile* tile, TileStateLayout& layout)
{
	layout = {};
	if (!tile || !tile->header || tile->header->polyCount < 0)
		return false;

	layout.headerSize = align4(sizeof(btsGroundQueryTileState));
	layout.polygonStatesSize = align4(
		sizeof(btsGroundQueryPolyState) * static_cast<std::size_t>(tile->header->polyCount));
	const std::size_t totalSize = layout.headerSize + layout.polygonStatesSize;
	if (totalSize > static_cast<std::size_t>(INT_MAX))
		return false;
	layout.totalSize = static_cast<int>(totalSize);
	return true;
}
} // namespace

int btsGroundQueryNavMesh::getTileStateSize(const btsGroundQueryMeshTile* tile) const
{
	TileStateLayout layout{};
	return calculateTileStateLayout(tile, layout) ? layout.totalSize : 0;
}

btsGroundQueryStatus btsGroundQueryNavMesh::storeTileState(
	const btsGroundQueryMeshTile* tile, unsigned char* data, const int maxDataSize) const
{
	TileStateLayout layout{};
	if (!calculateTileStateLayout(tile, layout) || !data)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	if (maxDataSize < layout.totalSize)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_BUFFER_TOO_SMALL;

	unsigned char* cursor = data;
	auto* tileState = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryTileState>(
		cursor, layout.headerSize);
	auto* polygonStates = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPolyState>(
		cursor, layout.polygonStatesSize);

	tileState->magic = BTS_GROUND_QUERY_NAVMESH_STATE_MAGIC;
	tileState->version = BTS_GROUND_QUERY_NAVMESH_STATE_VERSION;
	tileState->ref = getTileRef(tile);
	for (int index = 0; index < tile->header->polyCount; ++index)
	{
		polygonStates[index].flags = tile->polys[index].flags;
		polygonStates[index].area = tile->polys[index].getArea();
	}
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::restoreTileState(
	btsGroundQueryMeshTile* tile, const unsigned char* data, const int maxDataSize) const
{
	TileStateLayout layout{};
	if (!calculateTileStateLayout(tile, layout) || !data || maxDataSize < layout.totalSize)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	const unsigned char* cursor = data;
	const auto* tileState =
		btsGroundQueryGetThenAdvanceBufferPointer<const btsGroundQueryTileState>(
			cursor, layout.headerSize);
	const auto* polygonStates =
		btsGroundQueryGetThenAdvanceBufferPointer<const btsGroundQueryPolyState>(
			cursor, layout.polygonStatesSize);
	if (tileState->magic != BTS_GROUND_QUERY_NAVMESH_STATE_MAGIC)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_MAGIC;
	if (tileState->version != BTS_GROUND_QUERY_NAVMESH_STATE_VERSION)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_WRONG_VERSION;
	if (tileState->ref != getTileRef(tile))
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	for (int index = 0; index < tile->header->polyCount; ++index)
	{
		tile->polys[index].flags = polygonStates[index].flags;
		tile->polys[index].setArea(polygonStates[index].area);
	}
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::getOffMeshConnectionPolyEndPoints(
	btsGroundQueryPolyRef prevRef, btsGroundQueryPolyRef polyRef,
	float* startPos, float* endPos) const
{
	if (!startPos || !endPos)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;

	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	const btsGroundQueryStatus status = getTileAndPolyByRef(polyRef, &tile, &poly);
	if (btsGroundQueryStatusFailed(status))
		return status;
	if (poly->getType() != BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
		|| poly->vertCount < 2)
	{
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	}

	int startVertex = 0;
	int endVertex = 1;
	for (unsigned int linkIndex = poly->firstLink;
		 linkIndex != BTS_GROUND_QUERY_NULL_LINK;
		 linkIndex = tile->links[linkIndex].next)
	{
		if (tile->links[linkIndex].edge == 0U)
		{
			if (tile->links[linkIndex].ref != prevRef)
				btsGroundQuerySwap(startVertex, endVertex);
			break;
		}
	}

	btsGroundQueryVcopy(
		startPos, btsGroundQueryTupleAt(tile->verts, poly->verts[startVertex], 3));
	btsGroundQueryVcopy(
		endPos, btsGroundQueryTupleAt(tile->verts, poly->verts[endVertex], 3));
	return BTS_GROUND_QUERY_SUCCESS;
}

const btsGroundQueryOffMeshConnection*
btsGroundQueryNavMesh::getOffMeshConnectionByRef(const btsGroundQueryPolyRef ref) const
{
	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	if (btsGroundQueryStatusFailed(getTileAndPolyByRef(ref, &tile, &poly))
		|| poly->getType() != BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
	{
		return nullptr;
	}

	const unsigned int polygonIndex = static_cast<unsigned int>(poly - tile->polys);
	if (polygonIndex < static_cast<unsigned int>(tile->header->offMeshBase))
		return nullptr;
	const unsigned int connectionIndex =
		polygonIndex - static_cast<unsigned int>(tile->header->offMeshBase);
	if (connectionIndex >= static_cast<unsigned int>(tile->header->offMeshConCount))
		return nullptr;
	return &tile->offMeshCons[connectionIndex];
}

btsGroundQueryStatus btsGroundQueryNavMesh::setPolyFlags(
	const btsGroundQueryPolyRef ref, const unsigned short flags)
{
	btsGroundQueryMeshTile* tile = nullptr;
	btsGroundQueryPoly* poly = nullptr;
	const btsGroundQueryStatus status = getMutableTileAndPolyByRef(ref, &tile, &poly);
	if (btsGroundQueryStatusFailed(status))
		return status;
	poly->flags = flags;
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::getPolyFlags(
	const btsGroundQueryPolyRef ref, unsigned short* resultFlags) const
{
	if (!resultFlags)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	const btsGroundQueryStatus status = getTileAndPolyByRef(ref, &tile, &poly);
	if (btsGroundQueryStatusFailed(status))
		return status;
	*resultFlags = poly->flags;
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::setPolyArea(
	const btsGroundQueryPolyRef ref, const unsigned char area)
{
	if (area >= BTS_GROUND_QUERY_MAX_AREAS)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	btsGroundQueryMeshTile* tile = nullptr;
	btsGroundQueryPoly* poly = nullptr;
	const btsGroundQueryStatus status = getMutableTileAndPolyByRef(ref, &tile, &poly);
	if (btsGroundQueryStatusFailed(status))
		return status;
	poly->setArea(area);
	return BTS_GROUND_QUERY_SUCCESS;
}

btsGroundQueryStatus btsGroundQueryNavMesh::getPolyArea(
	const btsGroundQueryPolyRef ref, unsigned char* resultArea) const
{
	if (!resultArea)
		return BTS_GROUND_QUERY_FAILURE | BTS_GROUND_QUERY_INVALID_PARAM;
	const btsGroundQueryMeshTile* tile = nullptr;
	const btsGroundQueryPoly* poly = nullptr;
	const btsGroundQueryStatus status = getTileAndPolyByRef(ref, &tile, &poly);
	if (btsGroundQueryStatusFailed(status))
		return status;
	*resultArea = poly->getArea();
	return BTS_GROUND_QUERY_SUCCESS;
}
