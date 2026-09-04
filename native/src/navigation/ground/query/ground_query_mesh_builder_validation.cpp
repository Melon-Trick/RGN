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

#include "ground_query_mesh.h"

#include <cmath>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

namespace
{
constexpr unsigned short nullMeshIndex = 0xffff;

bool finiteVector3(const float* value)
{
	return std::isfinite(value[0]) && std::isfinite(value[1]) && std::isfinite(value[2]);
}
}

const char* btsGroundQueryNavMeshDataStatusName(const btsGroundQueryNavMeshDataStatus status)
{
	switch (status)
	{
	case BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS: return "success";
	case BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER: return "invalid-parameter";
	case BTS_GROUND_QUERY_NAVMESH_DATA_POLYGON_VERTEX_LIMIT: return "polygon-vertex-limit";
	case BTS_GROUND_QUERY_NAVMESH_DATA_TILE_VERTEX_LIMIT: return "tile-vertex-limit";
	case BTS_GROUND_QUERY_NAVMESH_DATA_SIZE_LIMIT: return "serialized-size-limit";
	case BTS_GROUND_QUERY_NAVMESH_DATA_ALLOCATION_FAILURE: return "allocation-failure";
	}
	return "unknown";
}

btsGroundQueryNavMeshDataStatus btsGroundQueryValidateNavMeshCreateParams(
	const btsGroundQueryNavMeshCreateParams* params, unsigned char** outData, int* outDataSize)
{
	if (!outData || !outDataSize)
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	*outData = nullptr;
	*outDataSize = 0;
	if (!params)
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	if (params->nvp > BTS_GROUND_QUERY_VERTS_PER_POLYGON)
		return BTS_GROUND_QUERY_NAVMESH_DATA_POLYGON_VERTEX_LIMIT;
	if (params->vertCount >= 0xffff)
		return BTS_GROUND_QUERY_NAVMESH_DATA_TILE_VERTEX_LIMIT;
	if (params->vertCount < 3 || !params->verts || params->polyCount < 1 || !params->polys
		|| !params->polyFlags || !params->polyAreas)
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	if (params->nvp < 3 || params->offMeshConCount < 0 || params->detailVertsCount < 0
		|| params->detailTriCount < 0 || !std::isfinite(params->cs) || params->cs <= 0.0f
		|| !std::isfinite(params->ch) || params->ch <= 0.0f
		|| !std::isfinite(params->walkableHeight) || params->walkableHeight < 0.0f
		|| !std::isfinite(params->walkableRadius) || params->walkableRadius < 0.0f
		|| !std::isfinite(params->walkableClimb) || params->walkableClimb < 0.0f
		|| !finiteVector3(params->bmin) || !finiteVector3(params->bmax)
		|| params->bmin[0] > params->bmax[0] || params->bmin[1] > params->bmax[1]
		|| params->bmin[2] > params->bmax[2])
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	const size_t polygonEdgeUpperBound =
		static_cast<size_t>(params->polyCount) * static_cast<size_t>(params->nvp);
	const size_t maximumLinkCount = polygonEdgeUpperBound * 3u
		+ static_cast<size_t>(params->offMeshConCount) * 4u;
	if (static_cast<size_t>(params->polyCount) * 2u * static_cast<size_t>(params->nvp)
		> static_cast<size_t>(INT_MAX)
		|| static_cast<size_t>(params->polyCount) * 4u > static_cast<size_t>(INT_MAX)
		|| static_cast<size_t>(params->offMeshConCount) * 6u > static_cast<size_t>(INT_MAX)
		|| maximumLinkCount > static_cast<size_t>(INT_MAX)
		|| static_cast<size_t>(params->polyCount)
			+ static_cast<size_t>(params->offMeshConCount) > static_cast<size_t>(INT_MAX)
		|| static_cast<size_t>(params->vertCount)
			+ static_cast<size_t>(params->offMeshConCount) * 2u > static_cast<size_t>(INT_MAX))
		return BTS_GROUND_QUERY_NAVMESH_DATA_SIZE_LIMIT;
	if (params->offMeshConCount > 0
		&& (!params->offMeshConVerts || !params->offMeshConRad || !params->offMeshConFlags
			|| !params->offMeshConAreas || !params->offMeshConDir))
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	if (!params->detailMeshes && (params->detailVertsCount > 0 || params->detailTriCount > 0))
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	if ((params->detailVertsCount > 0 && !params->detailVerts)
		|| (params->detailTriCount > 0 && !params->detailTris))
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;

	size_t uniqueDetailVertexCount = 0;
	for (int polygonIndex = 0; polygonIndex < params->polyCount; ++polygonIndex)
	{
		const size_t polygonOffset = static_cast<size_t>(polygonIndex)
			* static_cast<size_t>(params->nvp) * 2u;
		const unsigned short* polygon = &params->polys[polygonOffset];
		int polygonVertexCount = 0;
		for (int vertexIndex = 0; vertexIndex < params->nvp; ++vertexIndex)
		{
			if (polygon[vertexIndex] == nullMeshIndex)
				break;
			if (polygon[vertexIndex] >= params->vertCount)
				return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
			++polygonVertexCount;
		}
		if (polygonVertexCount < 3)
			return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
		if (!params->detailMeshes)
			continue;

		const size_t detailOffset = static_cast<size_t>(polygonIndex) * 4u;
		const size_t detailVertexBase = params->detailMeshes[detailOffset];
		const size_t detailVertexCount = params->detailMeshes[detailOffset + 1u];
		const size_t detailTriangleBase = params->detailMeshes[detailOffset + 2u];
		const size_t detailTriangleCount = params->detailMeshes[detailOffset + 3u];
		if (detailVertexCount < static_cast<size_t>(polygonVertexCount)
			|| detailVertexBase + detailVertexCount > static_cast<size_t>(params->detailVertsCount)
			|| detailTriangleBase + detailTriangleCount > static_cast<size_t>(params->detailTriCount))
			return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
		uniqueDetailVertexCount += detailVertexCount - static_cast<size_t>(polygonVertexCount);
		if (uniqueDetailVertexCount > static_cast<size_t>(INT_MAX))
			return BTS_GROUND_QUERY_NAVMESH_DATA_SIZE_LIMIT;
	}

	for (int connectionIndex = 0; connectionIndex < params->offMeshConCount; ++connectionIndex)
	{
		const float* endpoints =
			&params->offMeshConVerts[static_cast<size_t>(connectionIndex) * 6u];
		if (!finiteVector3(endpoints) || !finiteVector3(endpoints + 3)
			|| !std::isfinite(params->offMeshConRad[connectionIndex])
			|| params->offMeshConRad[connectionIndex] < 0.0f)
			return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	}
	return BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS;
}

btsGroundQueryNavMeshDataStatus btsGroundQueryCalculateNavMeshDataLayout(
	const int totalVertexCount, const int totalPolygonCount, const int maximumLinkCount,
	const int polygonCount, const int uniqueDetailVertexCount, const int detailTriangleCount,
	const int storedOffMeshConnectionCount, const int boundingVolumeNodeCount,
	btsGroundQueryNavMeshDataLayout& layout)
{
	layout = {};
	if (totalVertexCount < 0 || totalPolygonCount < 0 || maximumLinkCount < 0
		|| polygonCount < 0 || uniqueDetailVertexCount < 0 || detailTriangleCount < 0
		|| storedOffMeshConnectionCount < 0 || boundingVolumeNodeCount < 0)
		return BTS_GROUND_QUERY_NAVMESH_DATA_INVALID_PARAMETER;
	const auto align4 = [](const uint64_t value) { return (value + 3u) & ~uint64_t{3u}; };
	const uint64_t sizes[] = {
		align4(sizeof(btsGroundQueryMeshHeader)),
		align4(sizeof(float) * 3u * static_cast<uint64_t>(totalVertexCount)),
		align4(sizeof(btsGroundQueryPoly) * static_cast<uint64_t>(totalPolygonCount)),
		align4(sizeof(btsGroundQueryLink) * static_cast<uint64_t>(maximumLinkCount)),
		align4(sizeof(btsGroundQueryPolyDetail) * static_cast<uint64_t>(polygonCount)),
		align4(sizeof(float) * 3u * static_cast<uint64_t>(uniqueDetailVertexCount)),
		align4(sizeof(unsigned char) * 4u * static_cast<uint64_t>(detailTriangleCount)),
		align4(sizeof(btsGroundQueryBVNode) * static_cast<uint64_t>(boundingVolumeNodeCount)),
		align4(sizeof(btsGroundQueryOffMeshConnection)
			* static_cast<uint64_t>(storedOffMeshConnectionCount))
	};
	uint64_t totalSize = 0;
	for (const uint64_t size : sizes)
		totalSize += size;
	if (totalSize > static_cast<uint64_t>(INT_MAX))
		return BTS_GROUND_QUERY_NAVMESH_DATA_SIZE_LIMIT;

	layout.headerSize = static_cast<size_t>(sizes[0]);
	layout.verticesSize = static_cast<size_t>(sizes[1]);
	layout.polygonsSize = static_cast<size_t>(sizes[2]);
	layout.linksSize = static_cast<size_t>(sizes[3]);
	layout.detailMeshesSize = static_cast<size_t>(sizes[4]);
	layout.detailVerticesSize = static_cast<size_t>(sizes[5]);
	layout.detailTrianglesSize = static_cast<size_t>(sizes[6]);
	layout.boundingVolumeTreeSize = static_cast<size_t>(sizes[7]);
	layout.offMeshConnectionsSize = static_cast<size_t>(sizes[8]);
	layout.dataSize = static_cast<int>(totalSize);
	return BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS;
}
