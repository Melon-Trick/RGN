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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "ground_query_mesh.h"
#include "ground_query_common.h"
#include "ground_query_math.h"
#include "ground_query_mesh_builder.h"
#include "ground_query_allocation.h"

namespace
{
constexpr unsigned short MESH_NULL_IDX = 0xffff;

struct BVItem
{
	unsigned short bmin[3];
	unsigned short bmax[3];
	int i;
};

int compareItemX(const void* va, const void* vb)
{
	const BVItem* a = static_cast<const BVItem*>(va);
	const BVItem* b = static_cast<const BVItem*>(vb);
	if (a->bmin[0] < b->bmin[0])
		return -1;
	if (a->bmin[0] > b->bmin[0])
		return 1;
	return 0;
}

int compareItemY(const void* va, const void* vb)
{
	const BVItem* a = static_cast<const BVItem*>(va);
	const BVItem* b = static_cast<const BVItem*>(vb);
	if (a->bmin[1] < b->bmin[1])
		return -1;
	if (a->bmin[1] > b->bmin[1])
		return 1;
	return 0;
}

int compareItemZ(const void* va, const void* vb)
{
	const BVItem* a = static_cast<const BVItem*>(va);
	const BVItem* b = static_cast<const BVItem*>(vb);
	if (a->bmin[2] < b->bmin[2])
		return -1;
	if (a->bmin[2] > b->bmin[2])
		return 1;
	return 0;
}

void calcExtends(BVItem* items, const int imin, const int imax,
						unsigned short* bmin, unsigned short* bmax)
{
	bmin[0] = items[imin].bmin[0];
	bmin[1] = items[imin].bmin[1];
	bmin[2] = items[imin].bmin[2];

	bmax[0] = items[imin].bmax[0];
	bmax[1] = items[imin].bmax[1];
	bmax[2] = items[imin].bmax[2];

	for (int i = imin+1; i < imax; ++i)
	{
		const BVItem& it = items[i];
		if (it.bmin[0] < bmin[0]) bmin[0] = it.bmin[0];
		if (it.bmin[1] < bmin[1]) bmin[1] = it.bmin[1];
		if (it.bmin[2] < bmin[2]) bmin[2] = it.bmin[2];

		if (it.bmax[0] > bmax[0]) bmax[0] = it.bmax[0];
		if (it.bmax[1] > bmax[1]) bmax[1] = it.bmax[1];
		if (it.bmax[2] > bmax[2]) bmax[2] = it.bmax[2];
	}
}

inline int longestAxis(unsigned short x, unsigned short y, unsigned short z)
{
	int	axis = 0;
	unsigned short maxVal = x;
	if (y > maxVal)
	{
		axis = 1;
		maxVal = y;
	}
	if (z > maxVal)
	{
		axis = 2;
	}
	return axis;
}

void subdivide(BVItem* items, int imin, int imax, int& curNode, btsGroundQueryBVNode* nodes)
{
	int inum = imax - imin;
	int icur = curNode;

	btsGroundQueryBVNode& node = nodes[curNode++];

	if (inum == 1)
	{
		// Leaf
		node.bmin[0] = items[imin].bmin[0];
		node.bmin[1] = items[imin].bmin[1];
		node.bmin[2] = items[imin].bmin[2];

		node.bmax[0] = items[imin].bmax[0];
		node.bmax[1] = items[imin].bmax[1];
		node.bmax[2] = items[imin].bmax[2];

		node.i = items[imin].i;
	}
	else
	{
		// Split
		calcExtends(items, imin, imax, node.bmin, node.bmax);

		int	axis = longestAxis(node.bmax[0] - node.bmin[0],
							   node.bmax[1] - node.bmin[1],
							   node.bmax[2] - node.bmin[2]);

		if (axis == 0)
		{
			// Sort along x-axis
			qsort(items+imin, static_cast<size_t>(inum), sizeof(BVItem), compareItemX);
		}
		else if (axis == 1)
		{
			// Sort along y-axis
			qsort(items+imin, static_cast<size_t>(inum), sizeof(BVItem), compareItemY);
		}
		else
		{
			// Sort along z-axis
			qsort(items+imin, static_cast<size_t>(inum), sizeof(BVItem), compareItemZ);
		}

		int isplit = imin+inum/2;

		// Left
		subdivide(items, imin, isplit, curNode, nodes);
		// Right
		subdivide(items, isplit, imax, curNode, nodes);

		int iescape = curNode - icur;
		// Negative index means escape.
		node.i = -iescape;
	}
}

bool createBVTree(btsGroundQueryNavMeshCreateParams* params, btsGroundQueryBVNode* nodes)
{
	// Build tree
	const float quantFactor = 1.0f / params->cs;
	BVItem* items = static_cast<BVItem*>(btsGroundQueryAlloc(
		sizeof(BVItem) * static_cast<size_t>(params->polyCount), BTS_GROUND_QUERY_ALLOC_TEMP));
	if (!items)
		return false;
	for (int i = 0; i < params->polyCount; i++)
	{
		BVItem& it = items[i];
		it.i = i;
		// Calc polygon bounds. Use detail meshes if available.
		if (params->detailMeshes)
		{
			const unsigned int* detailMesh = btsGroundQueryTupleAt(params->detailMeshes, i, 4);
			const int vb = static_cast<int>(detailMesh[0]);
			const int ndv = static_cast<int>(detailMesh[1]);
			float bmin[3]{};
			float bmax[3]{};

			const float* dv = btsGroundQueryTupleAt(params->detailVerts, vb, 3);
			btsGroundQueryVcopy(bmin, dv);
			btsGroundQueryVcopy(bmax, dv);

			for (int j = 1; j < ndv; j++)
			{
				btsGroundQueryVmin(bmin, btsGroundQueryTupleAt(dv, j, 3));
				btsGroundQueryVmax(bmax, btsGroundQueryTupleAt(dv, j, 3));
			}

			// BV-tree uses cs for all dimensions
			it.bmin[0] = static_cast<unsigned short>(btsGroundQueryClamp(static_cast<int>((bmin[0] - params->bmin[0])*quantFactor), 0, 0xffff));
			it.bmin[1] = static_cast<unsigned short>(btsGroundQueryClamp(static_cast<int>((bmin[1] - params->bmin[1])*quantFactor), 0, 0xffff));
			it.bmin[2] = static_cast<unsigned short>(btsGroundQueryClamp(static_cast<int>((bmin[2] - params->bmin[2])*quantFactor), 0, 0xffff));

			it.bmax[0] = static_cast<unsigned short>(
				btsGroundQueryClamp(static_cast<int>((bmax[0] - params->bmin[0]) * quantFactor), 0, 0xffff));
			it.bmax[1] = static_cast<unsigned short>(
				btsGroundQueryClamp(static_cast<int>((bmax[1] - params->bmin[1]) * quantFactor), 0, 0xffff));
			it.bmax[2] = static_cast<unsigned short>(
				btsGroundQueryClamp(static_cast<int>((bmax[2] - params->bmin[2]) * quantFactor), 0, 0xffff));
		}
		else
		{
			const unsigned short* p = btsGroundQueryTupleAt(params->polys, i, params->nvp * 2);
			const unsigned short* firstVertex = btsGroundQueryTupleAt(params->verts, p[0], 3);
			it.bmin[0] = it.bmax[0] = firstVertex[0];
			it.bmin[1] = it.bmax[1] = firstVertex[1];
			it.bmin[2] = it.bmax[2] = firstVertex[2];

			for (int j = 1; j < params->nvp; ++j)
			{
				if (p[j] == MESH_NULL_IDX) break;
				const unsigned short* vertex = btsGroundQueryTupleAt(params->verts, p[j], 3);
				const unsigned short x = vertex[0];
				const unsigned short y = vertex[1];
				const unsigned short z = vertex[2];

				if (x < it.bmin[0]) it.bmin[0] = x;
				if (y < it.bmin[1]) it.bmin[1] = y;
				if (z < it.bmin[2]) it.bmin[2] = z;

				if (x > it.bmax[0]) it.bmax[0] = x;
				if (y > it.bmax[1]) it.bmax[1] = y;
				if (z > it.bmax[2]) it.bmax[2] = z;
			}
			// Remap y
			it.bmin[1] = static_cast<unsigned short>(btsGroundQueryMathFloorf(static_cast<float>(it.bmin[1]) * params->ch / params->cs));
			it.bmax[1] = static_cast<unsigned short>(btsGroundQueryMathCeilf(static_cast<float>(it.bmax[1]) * params->ch / params->cs));
		}
	}

	int curNode = 0;
	subdivide(items, 0, params->polyCount, curNode, nodes);

	btsGroundQueryFree(items);

	return true;
}

unsigned char classifyOffMeshPoint(const float* pt, const float* bmin, const float* bmax)
{
	static const unsigned char XP = 1<<0;
	static const unsigned char ZP = 1<<1;
	static const unsigned char XM = 1<<2;
	static const unsigned char ZM = 1<<3;

	unsigned char outcode = 0;
	outcode |= (pt[0] >= bmax[0]) ? XP : 0;
	outcode |= (pt[2] >= bmax[2]) ? ZP : 0;
	outcode |= (pt[0] < bmin[0])  ? XM : 0;
	outcode |= (pt[2] < bmin[2])  ? ZM : 0;

	switch (outcode)
	{
	case XP: return 0;
	case XP|ZP: return 1;
	case ZP: return 2;
	case XM|ZP: return 3;
	case XM: return 4;
	case XM|ZM: return 5;
	case ZM: return 6;
	case XP|ZM: return 7;
	default: return 0xff;
	};
}
}

/// @par
///
/// The output data array is allocated using the ground-query allocator (btsGroundQueryAlloc()).  The method
/// used to free the memory will be determined by how the tile is added to the navigation
/// mesh.
///
/// @see btsGroundQueryNavMesh, btsGroundQueryNavMesh::addTile()
btsGroundQueryNavMeshDataStatus btsGroundQueryCreateNavMeshData(
	btsGroundQueryNavMeshCreateParams* params, unsigned char** outData, int* outDataSize)
{
	const btsGroundQueryNavMeshDataStatus validation =
		btsGroundQueryValidateNavMeshCreateParams(params, outData, outDataSize);
	if (validation != BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
		return validation;

	const int nvp = params->nvp;

	// Classify off-mesh connection points. We store only the connections
	// whose start point is inside the tile.
	unsigned char* offMeshConClass = nullptr;
	int storedOffMeshConCount = 0;
	int offMeshConLinkCount = 0;

	if (params->offMeshConCount > 0)
	{
		offMeshConClass = static_cast<unsigned char*>(btsGroundQueryAlloc(
			sizeof(unsigned char) * static_cast<size_t>(params->offMeshConCount) * 2u,
			BTS_GROUND_QUERY_ALLOC_TEMP));
		if (!offMeshConClass)
			return BTS_GROUND_QUERY_NAVMESH_DATA_ALLOCATION_FAILURE;

		// Find tight height bounds, used for culling out off-mesh start locations.
		float hmin = FLT_MAX;
		float hmax = -FLT_MAX;

		if (params->detailVerts && params->detailVertsCount)
		{
			for (int i = 0; i < params->detailVertsCount; ++i)
			{
				const float h = btsGroundQueryTupleAt(params->detailVerts, i, 3)[1];
				hmin = btsGroundQueryMin(hmin,h);
				hmax = btsGroundQueryMax(hmax,h);
			}
		}
		else
		{
			for (int i = 0; i < params->vertCount; ++i)
			{
				const unsigned short* iv = btsGroundQueryTupleAt(params->verts, i, 3);
				const float h = params->bmin[1] + static_cast<float>(iv[1]) * params->ch;
				hmin = btsGroundQueryMin(hmin,h);
				hmax = btsGroundQueryMax(hmax,h);
			}
		}
		hmin -= params->walkableClimb;
		hmax += params->walkableClimb;
		float bmin[3]{};
		float bmax[3]{};
		btsGroundQueryVcopy(bmin, params->bmin);
		btsGroundQueryVcopy(bmax, params->bmax);
		bmin[1] = hmin;
		bmax[1] = hmax;

		for (int i = 0; i < params->offMeshConCount; ++i)
		{
			const float* endpoints = btsGroundQueryTupleAt(params->offMeshConVerts, i, 6);
			const float* p0 = endpoints;
			const float* p1 = endpoints + 3;
			unsigned char* pointClasses = btsGroundQueryTupleAt(offMeshConClass, i, 2);
			pointClasses[0] = classifyOffMeshPoint(p0, bmin, bmax);
			pointClasses[1] = classifyOffMeshPoint(p1, bmin, bmax);

			// Zero out off-mesh start positions which are not even potentially touching the mesh.
			if (pointClasses[0] == 0xff)
			{
				if (p0[1] < bmin[1] || p0[1] > bmax[1])
					pointClasses[0] = 0;
			}

			// Count how many links should be allocated for off-mesh connections.
			if (pointClasses[0] == 0xff)
				offMeshConLinkCount++;
			if (pointClasses[1] == 0xff)
				offMeshConLinkCount++;

			if (pointClasses[0] == 0xff)
				storedOffMeshConCount++;
		}
	}

	// Off-mesh connections are stored as polygons, adjust values.
	const int totPolyCount = params->polyCount + storedOffMeshConCount;
	const int totVertCount = params->vertCount + storedOffMeshConCount*2;

	// Find portal edges which are at tile borders.
	int edgeCount = 0;
	int portalCount = 0;
	for (int i = 0; i < params->polyCount; ++i)
	{
		const unsigned short* p = btsGroundQueryTupleAt(params->polys, i, 2 * nvp);
		for (int j = 0; j < nvp; ++j)
		{
			if (p[j] == MESH_NULL_IDX) break;
			edgeCount++;

			if (p[nvp+j] & 0x8000)
			{
				unsigned short dir = p[nvp+j] & 0xf;
				if (dir != 0xf)
					portalCount++;
			}
		}
	}

	const int maxLinkCount = edgeCount + portalCount*2 + offMeshConLinkCount*2;

	// Find unique detail vertices.
	int uniqueDetailVertCount = 0;
	int detailTriCount = 0;
	if (params->detailMeshes)
	{
		// Has detail mesh, count unique detail vertex count and use input detail tri count.
		detailTriCount = params->detailTriCount;
		for (int i = 0; i < params->polyCount; ++i)
		{
			const unsigned short* p = btsGroundQueryTupleAt(params->polys, i, 2 * nvp);
			const int ndv = static_cast<int>(btsGroundQueryTupleAt(params->detailMeshes, i, 4)[1]);
			int nv = 0;
			for (int j = 0; j < nvp; ++j)
			{
				if (p[j] == MESH_NULL_IDX) break;
				nv++;
			}
			uniqueDetailVertCount += ndv - nv;
		}
	}
	else
	{
		// No input detail mesh, build detail mesh from nav polys.
		uniqueDetailVertCount = 0; // No extra detail verts.
		detailTriCount = 0;
		for (int i = 0; i < params->polyCount; ++i)
		{
			const unsigned short* p = btsGroundQueryTupleAt(params->polys, i, 2 * nvp);
			int nv = 0;
			for (int j = 0; j < nvp; ++j)
			{
				if (p[j] == MESH_NULL_IDX) break;
				nv++;
			}
			detailTriCount += nv-2;
		}
	}

	btsGroundQueryNavMeshDataLayout layout{};
	const btsGroundQueryNavMeshDataStatus layoutStatus = btsGroundQueryCalculateNavMeshDataLayout(
		totVertCount, totPolyCount, maxLinkCount, params->polyCount, uniqueDetailVertCount,
		detailTriCount, storedOffMeshConCount, params->buildBvTree ? params->polyCount * 2 : 0,
		layout);
	if (layoutStatus != BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS)
	{
		btsGroundQueryFree(offMeshConClass);
		return layoutStatus;
	}
	const size_t headerSize = layout.headerSize;
	const size_t vertsSize = layout.verticesSize;
	const size_t polysSize = layout.polygonsSize;
	const size_t linksSize = layout.linksSize;
	const size_t detailMeshesSize = layout.detailMeshesSize;
	const size_t detailVertsSize = layout.detailVerticesSize;
	const size_t detailTrisSize = layout.detailTrianglesSize;
	const size_t bvTreeSize = layout.boundingVolumeTreeSize;
	const size_t offMeshConsSize = layout.offMeshConnectionsSize;
	const int dataSize = layout.dataSize;

	unsigned char* data = static_cast<unsigned char*>(btsGroundQueryAlloc(
		static_cast<size_t>(dataSize), BTS_GROUND_QUERY_ALLOC_PERM));
	if (!data)
	{
		btsGroundQueryFree(offMeshConClass);
		return BTS_GROUND_QUERY_NAVMESH_DATA_ALLOCATION_FAILURE;
	}
	memset(data, 0, static_cast<size_t>(dataSize));

	unsigned char* d = data;

	btsGroundQueryMeshHeader* header = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryMeshHeader>(d, headerSize);
	float* navVerts = btsGroundQueryGetThenAdvanceBufferPointer<float>(d, vertsSize);
	btsGroundQueryPoly* navPolys = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPoly>(d, polysSize);
	d += linksSize; // Ignore links; just leave enough space for them. They'll be created on load.
	btsGroundQueryPolyDetail* navDMeshes = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryPolyDetail>(d, detailMeshesSize);
	float* navDVerts = btsGroundQueryGetThenAdvanceBufferPointer<float>(d, detailVertsSize);
	unsigned char* navDTris = btsGroundQueryGetThenAdvanceBufferPointer<unsigned char>(d, detailTrisSize);
	btsGroundQueryBVNode* navBvtree = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryBVNode>(d, bvTreeSize);
	btsGroundQueryOffMeshConnection* offMeshCons = btsGroundQueryGetThenAdvanceBufferPointer<btsGroundQueryOffMeshConnection>(d, offMeshConsSize);


	// Store header
	header->magic = BTS_GROUND_QUERY_NAVMESH_MAGIC;
	header->version = BTS_GROUND_QUERY_NAVMESH_VERSION;
	header->x = params->tileX;
	header->y = params->tileY;
	header->layer = params->tileLayer;
	header->userId = params->userId;
	header->polyCount = totPolyCount;
	header->vertCount = totVertCount;
	header->maxLinkCount = maxLinkCount;
	btsGroundQueryVcopy(header->bmin, params->bmin);
	btsGroundQueryVcopy(header->bmax, params->bmax);
	header->detailMeshCount = params->polyCount;
	header->detailVertCount = uniqueDetailVertCount;
	header->detailTriCount = detailTriCount;
	header->bvQuantFactor = 1.0f / params->cs;
	header->offMeshBase = params->polyCount;
	header->walkableHeight = params->walkableHeight;
	header->walkableRadius = params->walkableRadius;
	header->walkableClimb = params->walkableClimb;
	header->offMeshConCount = storedOffMeshConCount;
	header->bvNodeCount = params->buildBvTree ? params->polyCount*2 : 0;

	const int offMeshVertsBase = params->vertCount;
	const int offMeshPolyBase = params->polyCount;

	// Store vertices
	// Mesh vertices
	for (int i = 0; i < params->vertCount; ++i)
	{
		const unsigned short* iv = btsGroundQueryTupleAt(params->verts, i, 3);
		float* v = btsGroundQueryTupleAt(navVerts, i, 3);
		v[0] = params->bmin[0] + static_cast<float>(iv[0]) * params->cs;
		v[1] = params->bmin[1] + static_cast<float>(iv[1]) * params->ch;
		v[2] = params->bmin[2] + static_cast<float>(iv[2]) * params->cs;
	}
	// Off-mesh link vertices.
	int n = 0;
	if (offMeshConClass)
	{
		for (int i = 0; i < params->offMeshConCount; ++i)
		{
			// Only store connections which start from this tile.
			if (btsGroundQueryTupleAt(offMeshConClass, i, 2)[0] == 0xff)
			{
				const float* linkv = btsGroundQueryTupleAt(params->offMeshConVerts, i, 6);
				float* v = btsGroundQueryTupleAt(navVerts, offMeshVertsBase + n * 2, 3);
				btsGroundQueryVcopy(v, linkv);
				btsGroundQueryVcopy(v + 3, linkv + 3);
				n++;
			}
		}
	}

	// Store polygons
	// Mesh polys
	for (int i = 0; i < params->polyCount; ++i)
	{
		const unsigned short* src = btsGroundQueryTupleAt(params->polys, i, 2 * nvp);
		btsGroundQueryPoly* p = &navPolys[i];
		p->vertCount = 0;
		p->flags = params->polyFlags[i];
		p->setArea(params->polyAreas[i]);
		p->setType(BTS_GROUND_QUERY_POLYTYPE_GROUND);
		for (int j = 0; j < nvp; ++j)
		{
			if (src[j] == MESH_NULL_IDX) break;
			p->verts[j] = src[j];
			if (src[nvp+j] & 0x8000)
			{
				// Border or portal edge.
				unsigned short dir = src[nvp+j] & 0xf;
				if (dir == 0xf) // Border
					p->neis[j] = 0;
				else if (dir == 0) // Portal x-
					p->neis[j] = BTS_GROUND_QUERY_EXT_LINK | 4;
				else if (dir == 1) // Portal z+
					p->neis[j] = BTS_GROUND_QUERY_EXT_LINK | 2;
				else if (dir == 2) // Portal x+
					p->neis[j] = BTS_GROUND_QUERY_EXT_LINK | 0;
				else if (dir == 3) // Portal z-
					p->neis[j] = BTS_GROUND_QUERY_EXT_LINK | 6;
			}
			else
			{
				// Normal connection
				p->neis[j] = src[nvp+j]+1;
			}

			p->vertCount++;
		}
	}
	// Off-mesh connection vertices.
	n = 0;
	if (offMeshConClass)
	{
		for (int i = 0; i < params->offMeshConCount; ++i)
		{
			// Only store connections which start from this tile.
			if (btsGroundQueryTupleAt(offMeshConClass, i, 2)[0] == 0xff)
			{
				btsGroundQueryPoly* p = &navPolys[offMeshPolyBase+n];
				p->vertCount = 2;
				p->verts[0] = static_cast<unsigned short>(offMeshVertsBase + n*2);
				p->verts[1] = static_cast<unsigned short>(offMeshVertsBase + n*2+1);
				p->flags = params->offMeshConFlags[i];
				p->setArea(params->offMeshConAreas[i]);
				p->setType(BTS_GROUND_QUERY_POLYTYPE_OFFMESH_CONNECTION);
				n++;
			}
		}
	}

	// Store detail meshes and vertices.
	// The nav polygon vertices are stored as the first vertices on each mesh.
	// We compress the mesh data by skipping them and using the navmesh coordinates.
	if (params->detailMeshes)
	{
		unsigned short vbase = 0;
		for (int i = 0; i < params->polyCount; ++i)
		{
			btsGroundQueryPolyDetail& dtl = navDMeshes[i];
			const unsigned int* detailMesh = btsGroundQueryTupleAt(params->detailMeshes, i, 4);
			const int vb = static_cast<int>(detailMesh[0]);
			const int ndv = static_cast<int>(detailMesh[1]);
			const int nv = navPolys[i].vertCount;
			dtl.vertBase = static_cast<unsigned int>(vbase);
			dtl.vertCount = static_cast<unsigned char>(ndv-nv);
			dtl.triBase = detailMesh[2];
			dtl.triCount = static_cast<unsigned char>(detailMesh[3]);
			// Copy vertices except the first 'nv' verts which are equal to nav poly verts.
			if (ndv-nv)
			{
				memcpy(btsGroundQueryTupleAt(navDVerts, static_cast<int>(vbase), 3),
					btsGroundQueryTupleAt(params->detailVerts, vb + nv, 3),
					sizeof(float) * 3u * static_cast<size_t>(ndv-nv));
				vbase += static_cast<unsigned short>(ndv-nv);
			}
		}
		// Store triangles.
		memcpy(navDTris, params->detailTris,
			sizeof(unsigned char) * 4u * static_cast<size_t>(params->detailTriCount));
	}
	else
	{
		// Create dummy detail mesh by triangulating polys.
		int tbase = 0;
		for (int i = 0; i < params->polyCount; ++i)
		{
			btsGroundQueryPolyDetail& dtl = navDMeshes[i];
			const int nv = navPolys[i].vertCount;
			dtl.vertBase = 0;
			dtl.vertCount = 0;
			dtl.triBase = static_cast<unsigned int>(tbase);
			dtl.triCount = static_cast<unsigned char>(nv-2);
			// Triangulate polygon (local indices).
			for (int j = 2; j < nv; ++j)
			{
				unsigned char* t = btsGroundQueryTupleAt(navDTris, tbase, 4);
				t[0] = 0;
				t[1] = static_cast<unsigned char>(j-1);
				t[2] = static_cast<unsigned char>(j);
				// Bit for each edge that belongs to poly boundary.
				t[3] = (1<<2);
				if (j == 2) t[3] |= (1<<0);
				if (j == nv-1) t[3] |= (1<<4);
				tbase++;
			}
		}
	}

	// Store and create BVtree.
	if (params->buildBvTree)
	{
		if (!createBVTree(params, navBvtree))
		{
			btsGroundQueryFree(data);
			btsGroundQueryFree(offMeshConClass);
			return BTS_GROUND_QUERY_NAVMESH_DATA_ALLOCATION_FAILURE;
		}
	}

	// Store Off-Mesh connections.
	n = 0;
	if (offMeshConClass)
	{
		for (int i = 0; i < params->offMeshConCount; ++i)
		{
			const unsigned char* pointClasses = btsGroundQueryTupleAt(offMeshConClass, i, 2);
			// Only store connections which start from this tile.
			if (pointClasses[0] == 0xff)
			{
				btsGroundQueryOffMeshConnection* con = &offMeshCons[n];
				con->poly = static_cast<unsigned short>(offMeshPolyBase + n);
				// Copy connection end-points.
				const float* endPts = btsGroundQueryTupleAt(params->offMeshConVerts, i, 6);
				btsGroundQueryVcopy(con->pos, endPts);
				btsGroundQueryVcopy(con->pos + 3, endPts + 3);
				con->rad = params->offMeshConRad[i];
				con->flags = params->offMeshConDir[i] ? BTS_GROUND_QUERY_OFFMESH_CON_BIDIR : 0;
				con->side = pointClasses[1];
				if (params->offMeshConUserID)
					con->userId = params->offMeshConUserID[i];
				n++;
			}
		}
	}

	btsGroundQueryFree(offMeshConClass);

	*outData = data;
	*outDataSize = dataSize;

	return BTS_GROUND_QUERY_NAVMESH_DATA_SUCCESS;
}
