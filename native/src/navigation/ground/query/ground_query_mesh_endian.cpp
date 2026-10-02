//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied warranty. In no event will the
// authors be held liable for any damages arising from the use of this software. Permission is
// granted to anyone to use this software for any purpose, including commercial applications, and
// to alter it and redistribute it freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not claim that you wrote the
//    original software. If you use this software in a product, an acknowledgment in the product
//    documentation would be appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being
//    the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include "ground_query_mesh_builder.h"

#include "ground_query_common.h"
#include "ground_query_mesh.h"

namespace
{
bool checkedLayout(
	const rgnGroundQueryMeshHeader& header, const int dataSize,
	rgnGroundQueryNavMeshDataLayout& layout)
{
	if (dataSize < 0 || header.polyCount < 0 || header.vertCount < 0
		|| header.maxLinkCount < 0 || header.detailMeshCount < 0
		|| header.detailVertCount < 0 || header.detailTriCount < 0
		|| header.bvNodeCount < 0 || header.offMeshConCount < 0 || header.offMeshBase < 0
		|| header.detailMeshCount > header.polyCount || header.offMeshBase > header.polyCount
		|| header.offMeshConCount > header.polyCount - header.offMeshBase)
		return false;
	const rgnGroundQueryNavMeshDataStatus status = rgnGroundQueryCalculateNavMeshDataLayout(
		header.vertCount, header.polyCount, header.maxLinkCount, header.detailMeshCount,
		header.detailVertCount, header.detailTriCount, header.offMeshConCount, header.bvNodeCount,
		layout);
	return status == RGN_GROUND_QUERY_NAVMESH_DATA_SUCCESS && layout.dataSize <= dataSize;
}
}

bool rgnGroundQueryNavMeshHeaderSwapEndian(unsigned char* data, const int dataSize)
{
	if (!data || dataSize < static_cast<int>(sizeof(rgnGroundQueryMeshHeader)))
		return false;
	rgnGroundQueryMeshHeader* header = reinterpret_cast<rgnGroundQueryMeshHeader*>(data);
	int swappedMagic = RGN_GROUND_QUERY_NAVMESH_MAGIC;
	int swappedVersion = RGN_GROUND_QUERY_NAVMESH_VERSION;
	rgnGroundQuerySwapEndian(&swappedMagic);
	rgnGroundQuerySwapEndian(&swappedVersion);
	if ((header->magic != RGN_GROUND_QUERY_NAVMESH_MAGIC
			|| header->version != RGN_GROUND_QUERY_NAVMESH_VERSION)
		&& (header->magic != swappedMagic || header->version != swappedVersion))
		return false;

	rgnGroundQuerySwapEndian(&header->magic);
	rgnGroundQuerySwapEndian(&header->version);
	rgnGroundQuerySwapEndian(&header->x);
	rgnGroundQuerySwapEndian(&header->y);
	rgnGroundQuerySwapEndian(&header->layer);
	rgnGroundQuerySwapEndian(&header->userId);
	rgnGroundQuerySwapEndian(&header->polyCount);
	rgnGroundQuerySwapEndian(&header->vertCount);
	rgnGroundQuerySwapEndian(&header->maxLinkCount);
	rgnGroundQuerySwapEndian(&header->detailMeshCount);
	rgnGroundQuerySwapEndian(&header->detailVertCount);
	rgnGroundQuerySwapEndian(&header->detailTriCount);
	rgnGroundQuerySwapEndian(&header->bvNodeCount);
	rgnGroundQuerySwapEndian(&header->offMeshConCount);
	rgnGroundQuerySwapEndian(&header->offMeshBase);
	rgnGroundQuerySwapEndian(&header->walkableHeight);
	rgnGroundQuerySwapEndian(&header->walkableRadius);
	rgnGroundQuerySwapEndian(&header->walkableClimb);
	for (int axis = 0; axis < 3; ++axis)
	{
		rgnGroundQuerySwapEndian(&header->bmin[axis]);
		rgnGroundQuerySwapEndian(&header->bmax[axis]);
	}
	rgnGroundQuerySwapEndian(&header->bvQuantFactor);
	return true;
}

bool rgnGroundQueryNavMeshDataSwapEndian(unsigned char* data, const int dataSize)
{
	if (!data || dataSize < static_cast<int>(sizeof(rgnGroundQueryMeshHeader)))
		return false;
	rgnGroundQueryMeshHeader* header = reinterpret_cast<rgnGroundQueryMeshHeader*>(data);
	if (header->magic != RGN_GROUND_QUERY_NAVMESH_MAGIC
		|| header->version != RGN_GROUND_QUERY_NAVMESH_VERSION)
		return false;

	rgnGroundQueryNavMeshDataLayout layout{};
	if (!checkedLayout(*header, dataSize, layout))
		return false;
	unsigned char* cursor = data + layout.headerSize;
	float* vertices = rgnGroundQueryGetThenAdvanceBufferPointer<float>(cursor, layout.verticesSize);
	rgnGroundQueryPoly* polygons =
		rgnGroundQueryGetThenAdvanceBufferPointer<rgnGroundQueryPoly>(cursor, layout.polygonsSize);
	cursor += layout.linksSize;
	rgnGroundQueryPolyDetail* detailMeshes =
		rgnGroundQueryGetThenAdvanceBufferPointer<rgnGroundQueryPolyDetail>(
			cursor, layout.detailMeshesSize);
	float* detailVertices =
		rgnGroundQueryGetThenAdvanceBufferPointer<float>(cursor, layout.detailVerticesSize);
	cursor += layout.detailTrianglesSize;
	rgnGroundQueryBVNode* boundingVolumeTree =
		rgnGroundQueryGetThenAdvanceBufferPointer<rgnGroundQueryBVNode>(
			cursor, layout.boundingVolumeTreeSize);
	rgnGroundQueryOffMeshConnection* offMeshConnections =
		rgnGroundQueryGetThenAdvanceBufferPointer<rgnGroundQueryOffMeshConnection>(
			cursor, layout.offMeshConnectionsSize);

	for (int index = 0; index < header->vertCount * 3; ++index)
		rgnGroundQuerySwapEndian(&vertices[index]);
	for (int index = 0; index < header->polyCount; ++index)
	{
		rgnGroundQueryPoly& polygon = polygons[index];
		for (int vertex = 0; vertex < RGN_GROUND_QUERY_VERTS_PER_POLYGON; ++vertex)
		{
			rgnGroundQuerySwapEndian(&polygon.verts[vertex]);
			rgnGroundQuerySwapEndian(&polygon.neis[vertex]);
		}
		rgnGroundQuerySwapEndian(&polygon.flags);
	}
	for (int index = 0; index < header->detailMeshCount; ++index)
	{
		rgnGroundQuerySwapEndian(&detailMeshes[index].vertBase);
		rgnGroundQuerySwapEndian(&detailMeshes[index].triBase);
	}
	for (int index = 0; index < header->detailVertCount * 3; ++index)
		rgnGroundQuerySwapEndian(&detailVertices[index]);
	for (int index = 0; index < header->bvNodeCount; ++index)
	{
		for (int axis = 0; axis < 3; ++axis)
		{
			rgnGroundQuerySwapEndian(&boundingVolumeTree[index].bmin[axis]);
			rgnGroundQuerySwapEndian(&boundingVolumeTree[index].bmax[axis]);
		}
		rgnGroundQuerySwapEndian(&boundingVolumeTree[index].i);
	}
	for (int index = 0; index < header->offMeshConCount; ++index)
	{
		for (float& coordinate : offMeshConnections[index].pos)
			rgnGroundQuerySwapEndian(&coordinate);
		rgnGroundQuerySwapEndian(&offMeshConnections[index].rad);
		rgnGroundQuerySwapEndian(&offMeshConnections[index].poly);
	}
	return true;
}
