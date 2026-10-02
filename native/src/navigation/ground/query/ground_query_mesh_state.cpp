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
#include <climits>
#include <cstddef>

#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include "ground_query_status.h"

namespace
{
struct rgnGroundQueryTileState
{
	int magic;
	int version;
	rgnGroundQueryTileRef ref;
};

struct rgnGroundQueryPolyState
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

bool calculateTileStateLayout(const rgnGroundQueryMeshTile* tile, TileStateLayout& layout)
{
	layout = {};
	if (!tile || !tile->header || tile->header->polyCount < 0)
		return false;

	layout.headerSize = align4(sizeof(rgnGroundQueryTileState));
	layout.polygonStatesSize = align4(
		sizeof(rgnGroundQueryPolyState) * static_cast<std::size_t>(tile->header->polyCount));
	const std::size_t totalSize = layout.headerSize + layout.polygonStatesSize;
	if (totalSize > static_cast<std::size_t>(INT_MAX))
		return false;
	layout.totalSize = static_cast<int>(totalSize);
	return true;
}
} // namespace

int rgnGroundQueryNavMesh::getTileStateSize(const rgnGroundQueryMeshTile* tile) const
{
	TileStateLayout layout{};
	return calculateTileStateLayout(tile, layout) ? layout.totalSize : 0;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::storeTileState(
	const rgnGroundQueryMeshTile* tile, unsigned char* data, const int maxDataSize) const
{
	TileStateLayout layout{};
	if (!calculateTileStateLayout(tile, layout) || !data)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	if (maxDataSize < layout.totalSize)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_BUFFER_TOO_SMALL;

	unsigned char* cursor = data;
	auto* tileState = rgnGroundQueryGetThenAdvanceBufferPointer<rgnGroundQueryTileState>(
		cursor, layout.headerSize);
	auto* polygonStates = rgnGroundQueryGetThenAdvanceBufferPointer<rgnGroundQueryPolyState>(
		cursor, layout.polygonStatesSize);

	tileState->magic = RGN_GROUND_QUERY_NAVMESH_STATE_MAGIC;
	tileState->version = RGN_GROUND_QUERY_NAVMESH_STATE_VERSION;
	tileState->ref = getTileRef(tile);
	for (int index = 0; index < tile->header->polyCount; ++index)
	{
		polygonStates[index].flags = tile->polys[index].flags;
		polygonStates[index].area = tile->polys[index].getArea();
	}
	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::restoreTileState(
	rgnGroundQueryMeshTile* tile, const unsigned char* data, const int maxDataSize) const
{
	TileStateLayout layout{};
	if (!calculateTileStateLayout(tile, layout) || !data || maxDataSize < layout.totalSize)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	const unsigned char* cursor = data;
	const auto* tileState =
		rgnGroundQueryGetThenAdvanceBufferPointer<const rgnGroundQueryTileState>(
			cursor, layout.headerSize);
	const auto* polygonStates =
		rgnGroundQueryGetThenAdvanceBufferPointer<const rgnGroundQueryPolyState>(
			cursor, layout.polygonStatesSize);
	if (tileState->magic != RGN_GROUND_QUERY_NAVMESH_STATE_MAGIC)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_WRONG_MAGIC;
	if (tileState->version != RGN_GROUND_QUERY_NAVMESH_STATE_VERSION)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_WRONG_VERSION;
	if (tileState->ref != getTileRef(tile))
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	for (int index = 0; index < tile->header->polyCount; ++index)
	{
		tile->polys[index].flags = polygonStates[index].flags;
		tile->polys[index].setArea(polygonStates[index].area);
	}
	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::getOffMeshConnectionPolyEndPoints(
	rgnGroundQueryPolyRef prevRef, rgnGroundQueryPolyRef polyRef,
	float* startPos, float* endPos) const
{
	if (!startPos || !endPos)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;

	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	const rgnGroundQueryStatus status = getTileAndPolyByRef(polyRef, &tile, &poly);
	if (rgnGroundQueryStatusFailed(status))
		return status;
	if (poly->getType() != RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION
		|| poly->vertCount < 2)
	{
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	}

	int startVertex = 0;
	int endVertex = 1;
	for (unsigned int linkIndex = poly->firstLink;
		 linkIndex != RGN_GROUND_QUERY_NULL_LINK;
		 linkIndex = tile->links[linkIndex].next)
	{
		if (tile->links[linkIndex].edge == 0U)
		{
			if (tile->links[linkIndex].ref != prevRef)
				rgnGroundQuerySwap(startVertex, endVertex);
			break;
		}
	}

	rgnGroundQueryVcopy(
		startPos, rgnGroundQueryTupleAt(tile->verts, poly->verts[startVertex], 3));
	rgnGroundQueryVcopy(
		endPos, rgnGroundQueryTupleAt(tile->verts, poly->verts[endVertex], 3));
	return RGN_GROUND_QUERY_SUCCESS;
}

const rgnGroundQueryOffMeshConnection*
rgnGroundQueryNavMesh::getOffMeshConnectionByRef(const rgnGroundQueryPolyRef ref) const
{
	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	if (rgnGroundQueryStatusFailed(getTileAndPolyByRef(ref, &tile, &poly))
		|| poly->getType() != RGN_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION)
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

rgnGroundQueryStatus rgnGroundQueryNavMesh::setPolyFlags(
	const rgnGroundQueryPolyRef ref, const unsigned short flags)
{
	rgnGroundQueryMeshTile* tile = nullptr;
	rgnGroundQueryPoly* poly = nullptr;
	const rgnGroundQueryStatus status = getMutableTileAndPolyByRef(ref, &tile, &poly);
	if (rgnGroundQueryStatusFailed(status))
		return status;
	poly->flags = flags;
	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::getPolyFlags(
	const rgnGroundQueryPolyRef ref, unsigned short* resultFlags) const
{
	if (!resultFlags)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	const rgnGroundQueryStatus status = getTileAndPolyByRef(ref, &tile, &poly);
	if (rgnGroundQueryStatusFailed(status))
		return status;
	*resultFlags = poly->flags;
	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::setPolyArea(
	const rgnGroundQueryPolyRef ref, const unsigned char area)
{
	if (area >= RGN_GROUND_QUERY_MAX_AREAS)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	rgnGroundQueryMeshTile* tile = nullptr;
	rgnGroundQueryPoly* poly = nullptr;
	const rgnGroundQueryStatus status = getMutableTileAndPolyByRef(ref, &tile, &poly);
	if (rgnGroundQueryStatusFailed(status))
		return status;
	poly->setArea(area);
	return RGN_GROUND_QUERY_SUCCESS;
}

rgnGroundQueryStatus rgnGroundQueryNavMesh::getPolyArea(
	const rgnGroundQueryPolyRef ref, unsigned char* resultArea) const
{
	if (!resultArea)
		return RGN_GROUND_QUERY_FAILURE | RGN_GROUND_QUERY_INVALID_PARAM;
	const rgnGroundQueryMeshTile* tile = nullptr;
	const rgnGroundQueryPoly* poly = nullptr;
	const rgnGroundQueryStatus status = getTileAndPolyByRef(ref, &tile, &poly);
	if (rgnGroundQueryStatusFailed(status))
		return status;
	*resultArea = poly->getArea();
	return RGN_GROUND_QUERY_SUCCESS;
}
