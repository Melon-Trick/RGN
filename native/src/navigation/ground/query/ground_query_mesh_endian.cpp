//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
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
	const btsGroundQueryMeshHeader& header, const int dataSize,
	btsGroundQueryNavMeshDataLayout& layout)
{
	if (dataSize < 0 || header.polyCount < 0 || header.vertCount < 0
		|| header.maxLinkCount < 0 || header.detailMeshCount < 0
		|| header.detailVertCount < 0 || header.detailTriCount < 0
		|| header.bvNodeCount < 0 || header.offMeshConCount < 0 || header.offMeshBase < 0
		|| header.detailMeshCount > header.polyCount || header.offMeshBase > header.polyCount
		|| header.offMeshConCount > header.polyCount - header.offMeshBase)
		return false;
	const btsGroundQueryNavMeshDataStatus status = btsGroundQueryCalculateNavMeshDataLayout(
		header.vertCount, header.polyCount, header.maxLinkCount, header.detailMeshCount,
		header.detailVertCount, header.detailTriCount, header.offMeshConCount, header.bvNodeCount,
		layout);
	return status == BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS && layout.dataSize <= dataSize;
}
}

bool btsGroundQueryNavMeshHeaderSwapEndian(unsigned char* data, const int dataSize)
{
	if (!data || dataSize < static_cast<int>(sizeof(btsGroundQueryMeshHeader)))
		return false;
	btsGroundQueryMeshHeader* header = reinterpret_cast<btsGroundQueryMeshHeader*>(data);
	int swappedMagic = BTS_GROUND_QUERY_NAVMESH_MAGIC;
	int swappedVersion = BTS_GROUND_QUERY_NAVMESH_VERSION;
	btsGroundQuerySwapEndian(&swappedMagic);
	btsGroundQuerySwapEndian(&swappedVersion);
	if ((header->magic != BTS_GROUND_QUERY_NAVMESH_MAGIC
			|| header->version != BTS_GROUND_QUERY_NAVMESH_VERSION)
		&& (header->magic != swappedMagic || header->version != swappedVersion))
		return false;

	btsGroundQuerySwapEndian(&header->magic);
	btsGroundQuerySwapEndian(&header->version);
	btsGroundQuerySwapEndian(&header->x);
	btsGroundQuerySwapEndian(&header->y);
	btsGroundQuerySwapEndian(&header->layer);
	btsGroundQuerySwapEndian(&header->userId);
	btsGroundQuerySwapEndian(&header->polyCount);
	btsGroundQuerySwapEndian(&header->vertCount);
	btsGroundQuerySwapEndian(&header->maxLinkCount);
	btsGroundQuerySwapEndian(&header->detailMeshCount);
	btsGroundQuerySwapEndian(&header->detailVertCount);
	btsGroundQuerySwapEndian(&header->detailTriCount);
	btsGroundQuerySwapEndian(&header->bvNodeCount);
	btsGroundQuerySwapEndian(&header->offMeshConCount);
	btsGroundQuerySwapEndian(&header->offMeshBase);
	btsGroundQuerySwapEndian(&header->walkableHeight);
	btsGroundQuerySwapEndian(&header->walkableRadius);
	btsGroundQuerySwapEndian(&header->walkableClimb);
	for (int axis = 0; axis < 3; ++axis)
	{
		btsGroundQuerySwapEndian(&header->bmin[axis]);
		btsGroundQuerySwapEndian(&header->bmax[axis]);
	}
	btsGroundQuerySwapEndian(&header->bvQuantFactor);
	return true;
}

bool btsGroundQueryNavMeshDataSwapEndian(unsigned char* data, const int dataSize)
{
	if (!data || dataSize < static_cast<int>(sizeof(btsGroundQueryMeshHeader)))
		return false;
	btsGroundQueryMeshHeader* header = reinterpret_cast<btsGroundQueryMeshHeader*>(data);
	if (header->magic != BTS_GROUND_QUERY_NAVMESH_MAGIC
		|| header->version != BTS_GROUND_QUERY_NAVMESH_VERSION)
		return false;

	btsGroundQueryNavMeshDataLayout layout{};
	if (!checkedLayout(*header, dataSize, layout))
		return false;
	unsigned char* cursor = data + layout.headerSize;
	float* vertices = btsGroundQueryGetThenAdvanceBufferPointer<float>(cursor, layout.verticesSize);
	btsGroundQueryPoly* polygons =
		btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPoly>(cursor, layout.polygonsSize);
	cursor += layout.linksSize;
	btsGroundQueryPolyDetail* detailMeshes =
		btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPolyDetail>(
			cursor, layout.detailMeshesSize);
	float* detailVertices =
		btsGroundQueryGetThenAdvanceBufferPointer<float>(cursor, layout.detailVerticesSize);
	cursor += layout.detailTrianglesSize;
	btsGroundQueryBVNode* boundingVolumeTree =
		btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryBVNode>(
			cursor, layout.boundingVolumeTreeSize);
	btsGroundQueryOffMeshConnection* offMeshConnections =
		btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryOffMeshConnection>(
			cursor, layout.offMeshConnectionsSize);

	for (int index = 0; index < header->vertCount * 3; ++index)
		btsGroundQuerySwapEndian(&vertices[index]);
	for (int index = 0; index < header->polyCount; ++index)
	{
		btsGroundQueryPoly& polygon = polygons[index];
		for (int vertex = 0; vertex < BTS_GROUND_QUERY_VERTS_PER_POLYGON; ++vertex)
		{
			btsGroundQuerySwapEndian(&polygon.verts[vertex]);
			btsGroundQuerySwapEndian(&polygon.neis[vertex]);
		}
		btsGroundQuerySwapEndian(&polygon.flags);
	}
	for (int index = 0; index < header->detailMeshCount; ++index)
	{
		btsGroundQuerySwapEndian(&detailMeshes[index].vertBase);
		btsGroundQuerySwapEndian(&detailMeshes[index].triBase);
	}
	for (int index = 0; index < header->detailVertCount * 3; ++index)
		btsGroundQuerySwapEndian(&detailVertices[index]);
	for (int index = 0; index < header->bvNodeCount; ++index)
	{
		for (int axis = 0; axis < 3; ++axis)
		{
			btsGroundQuerySwapEndian(&boundingVolumeTree[index].bmin[axis]);
			btsGroundQuerySwapEndian(&boundingVolumeTree[index].bmax[axis]);
		}
		btsGroundQuerySwapEndian(&boundingVolumeTree[index].i);
	}
	for (int index = 0; index < header->offMeshConCount; ++index)
	{
		for (int coordinate = 0; coordinate < 6; ++coordinate)
			btsGroundQuerySwapEndian(&offMeshConnections[index].pos[coordinate]);
		btsGroundQuerySwapEndian(&offMeshConnections[index].rad);
		btsGroundQuerySwapEndian(&offMeshConnections[index].poly);
	}
	return true;
}
