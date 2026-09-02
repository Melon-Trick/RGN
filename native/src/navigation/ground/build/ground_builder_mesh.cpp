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
#include <math.h>
#include <string.h>
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"
#include "ground_builder_mesh_internal.h"

using btsGroundBuildMeshInternal::bufferAt;
using btsGroundBuildMeshInternal::bufferCount;

/// @par
///
/// @note If the mesh data is to be used to construct a BTS Ground Query navigation mesh, then the upper
/// limit must be restricted to <= #BTS_GROUND_QUERY_VERTS_PER_POLYGON.
///
/// @see btsGroundBuildAllocPolyMesh, btsGroundBuildContourSet, btsGroundBuildPolyMesh, btsGroundBuildConfig
bool btsGroundBuildBuildPolyMesh(btsGroundBuildContext* ctx, const btsGroundBuildContourSet& cset, const int nvp, btsGroundBuildPolyMesh& mesh)
{
	btsGroundBuildAssert(ctx);
	
	btsGroundBuildScopedTimer timer(ctx, BTS_GROUND_BUILD_TIMER_BUILD_POLYMESH);

	btsGroundBuildVcopy(mesh.bmin, cset.bmin);
	btsGroundBuildVcopy(mesh.bmax, cset.bmax);
	mesh.cs = cset.cs;
	mesh.ch = cset.ch;
	mesh.borderSize = cset.borderSize;
	mesh.maxEdgeError = cset.maxError;
	
	int maxVertices = 0;
	int maxTris = 0;
	int maxVertsPerCont = 0;
	for (int i = 0; i < cset.nconts; ++i)
	{
		// Skip null contours.
		if (cset.conts[i].nverts < 3) continue;
		maxVertices += cset.conts[i].nverts;
		maxTris += cset.conts[i].nverts - 2;
		maxVertsPerCont = btsGroundBuildMax(maxVertsPerCont, cset.conts[i].nverts);
	}
	
	if (maxVertices >= 0xfffe)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Too many vertices %d.", maxVertices);
		return false;
	}

    btsGroundBuildScopedDelete<unsigned char> vflags(
        static_cast<unsigned char*>(btsGroundBuildAlloc(sizeof(unsigned char) * bufferCount(maxVertices), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!vflags)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'vflags' (%d).", maxVertices);
		return false;
	}
	memset(vflags, 0, bufferCount(maxVertices));
	
	mesh.verts = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * bufferCount(maxVertices, 3), BTS_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.verts)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'mesh.verts' (%d).", maxVertices);
		return false;
	}
	mesh.polys = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * bufferCount(maxTris, nvp, 2), BTS_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.polys)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'mesh.polys' (%d).", maxTris*nvp*2);
		return false;
	}
	mesh.regs = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * bufferCount(maxTris), BTS_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.regs)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'mesh.regs' (%d).", maxTris);
		return false;
	}
	mesh.areas = static_cast<unsigned char*>(btsGroundBuildAlloc(
	    sizeof(unsigned char) * bufferCount(maxTris), BTS_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.areas)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'mesh.areas' (%d).", maxTris);
		return false;
	}
	
	mesh.nverts = 0;
	mesh.npolys = 0;
	mesh.nvp = nvp;
	mesh.maxpolys = maxTris;
	
	memset(mesh.verts, 0, sizeof(unsigned short) * bufferCount(maxVertices, 3));
	memset(mesh.polys, 0xff, sizeof(unsigned short) * bufferCount(maxTris, nvp, 2));
	memset(mesh.regs, 0, sizeof(unsigned short) * bufferCount(maxTris));
	memset(mesh.areas, 0, sizeof(unsigned char) * bufferCount(maxTris));

    btsGroundBuildScopedDelete<int> nextVert(
        static_cast<int*>(btsGroundBuildAlloc(sizeof(int) * bufferCount(maxVertices), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!nextVert)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'nextVert' (%d).", maxVertices);
		return false;
	}
	memset(nextVert, 0, sizeof(int) * bufferCount(maxVertices));

    btsGroundBuildScopedDelete<int> firstVert(
	    static_cast<int*>(btsGroundBuildAlloc(sizeof(int) * btsGroundBuildMeshInternal::vertexBucketCount,
	                                          BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!firstVert)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'firstVert' (%d).",
		         btsGroundBuildMeshInternal::vertexBucketCount);
		return false;
	}
	for (int i = 0; i < btsGroundBuildMeshInternal::vertexBucketCount; ++i)
		firstVert[i] = -1;

    btsGroundBuildScopedDelete<int> indices(
        static_cast<int*>(btsGroundBuildAlloc(sizeof(int) * bufferCount(maxVertsPerCont), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!indices)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'indices' (%d).", maxVertsPerCont);
		return false;
	}
    btsGroundBuildScopedDelete<int> tris(
        static_cast<int*>(btsGroundBuildAlloc(sizeof(int) * bufferCount(maxVertsPerCont, 3), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!tris)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'tris' (%d).", maxVertsPerCont*3);
		return false;
	}
	int* const triangleBuffer = tris;
    btsGroundBuildScopedDelete<unsigned short> polys(static_cast<unsigned short*>(
        btsGroundBuildAlloc(sizeof(unsigned short) * bufferCount(maxVertsPerCont + 1, nvp), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!polys)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'polys' (%d).", maxVertsPerCont*nvp);
		return false;
	}
	unsigned short* const polygonBuffer = polys;
	unsigned short* tmpPoly = bufferAt(polygonBuffer, maxVertsPerCont, nvp);

	for (int i = 0; i < cset.nconts; ++i)
	{
		btsGroundBuildContour& cont = cset.conts[i];
		
		// Skip null contours.
		if (cont.nverts < 3)
			continue;
		
		// Triangulate contour
		for (int j = 0; j < cont.nverts; ++j)
			indices[j] = j;
			
		int ntris = btsGroundBuildMeshInternal::triangulate(cont.nverts, cont.verts, &indices[0], &tris[0]);
		if (ntris <= 0)
		{
			// Bad triangulation, should not happen.
/*			printf("\tconst float bmin[3] = {%ff,%ff,%ff};\n", cset.bmin[0], cset.bmin[1], cset.bmin[2]);
			printf("\tconst float cs = %ff;\n", cset.cs);
			printf("\tconst float ch = %ff;\n", cset.ch);
			printf("\tconst int verts[] = {\n");
			for (int k = 0; k < cont.nverts; ++k)
			{
				const int* v = &cont.verts[k*4];
				printf("\t\t%d,%d,%d,%d,\n", v[0], v[1], v[2], v[3]);
			}
			printf("\t};\n\tconst int nverts = sizeof(verts)/(sizeof(int)*4);\n");*/
			ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "btsGroundBuildBuildPolyMesh: Bad triangulation Contour %d.", i);
			ntris = -ntris;
		}
				
		// Add and merge vertices.
		for (int j = 0; j < cont.nverts; ++j)
		{
			const int* v = bufferAt(cont.verts, j, 4);
			indices[j] = btsGroundBuildMeshInternal::addVertex(static_cast<unsigned short>(v[0]), static_cast<unsigned short>(v[1]), static_cast<unsigned short>(v[2]),
								   mesh.verts, firstVert, nextVert, mesh.nverts);
			if (v[3] & BTS_GROUND_BUILD_BORDER_VERTEX)
			{
				// This vertex should be removed.
				vflags[indices[j]] = 1;
			}
		}

		// Build initial polygons.
		int npolys = 0;
		memset(polygonBuffer, 0xff, sizeof(unsigned short) * bufferCount(maxVertsPerCont, nvp));
		for (int j = 0; j < ntris; ++j)
		{
			int* t = bufferAt(triangleBuffer, j, 3);
			if (t[0] != t[1] && t[0] != t[2] && t[1] != t[2])
			{
				unsigned short* polygon = bufferAt(polygonBuffer, npolys, nvp);
                polygon[0] = static_cast<unsigned short>(indices[t[0]]);
                polygon[1] = static_cast<unsigned short>(indices[t[1]]);
                polygon[2] = static_cast<unsigned short>(indices[t[2]]);
                npolys++;
			}
		}
		if (!npolys)
			continue;
		
		// Merge polygons.
		if (nvp > 3)
		{
			for(;;)
			{
				// Find best polygons to merge.
				int bestMergeVal = 0;
				int bestPa = 0, bestPb = 0, bestEa = 0, bestEb = 0;
				
				for (int j = 0; j < npolys-1; ++j)
				{
					unsigned short* pj = bufferAt(polygonBuffer, j, nvp);
					for (int k = j+1; k < npolys; ++k)
					{
						unsigned short* pk = bufferAt(polygonBuffer, k, nvp);
						int ea = 0;
						int eb = 0;
						int v = btsGroundBuildMeshInternal::getPolyMergeValue(pj, pk, mesh.verts, ea, eb, nvp);
						if (v > bestMergeVal)
						{
							bestMergeVal = v;
							bestPa = j;
							bestPb = k;
							bestEa = ea;
							bestEb = eb;
						}
					}
				}
				
				if (bestMergeVal > 0)
				{
					// Found best, merge.
					unsigned short* pa = bufferAt(polygonBuffer, bestPa, nvp);
					unsigned short* pb = bufferAt(polygonBuffer, bestPb, nvp);
					btsGroundBuildMeshInternal::mergePolyVerts(pa, pb, bestEa, bestEb, tmpPoly, nvp);
					unsigned short* lastPoly = bufferAt(polygonBuffer, npolys - 1, nvp);
					if (pb != lastPoly)
						memcpy(pb, lastPoly, sizeof(unsigned short) * bufferCount(nvp));
					npolys--;
				}
				else
				{
					// Could not merge any polygons, stop.
					break;
				}
			}
		}
		
		// Store polygons.
		for (int j = 0; j < npolys; ++j)
		{
			unsigned short* p = bufferAt(mesh.polys, mesh.npolys, nvp * 2);
			unsigned short* q = bufferAt(polygonBuffer, j, nvp);
			for (int k = 0; k < nvp; ++k)
				p[k] = q[k];
			mesh.regs[mesh.npolys] = cont.reg;
			mesh.areas[mesh.npolys] = cont.area;
			mesh.npolys++;
			if (mesh.npolys > maxTris)
			{
				ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Too many polygons %d (max:%d).", mesh.npolys, maxTris);
				return false;
			}
		}
	}
	
	
	// Remove edge vertices.
	for (int i = 0; i < mesh.nverts; ++i)
	{
		if (vflags[i])
		{
			if (!btsGroundBuildMeshInternal::canRemoveVertex(ctx, mesh, static_cast<unsigned short>(i)))
				continue;
			if (!btsGroundBuildMeshInternal::removeVertex(ctx, mesh, static_cast<unsigned short>(i), maxTris))
			{
				// Failed to remove vertex
				ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Failed to remove edge vertex %d.", i);
				return false;
			}
			// Remove vertex
			// Note: mesh.nverts is already decremented inside removeVertex()!
			// Fixup vertex flags
			for (int j = i; j < mesh.nverts; ++j)
				vflags[j] = vflags[j+1];
			--i;
		}
	}
	
	// Calculate adjacency.
	if (!btsGroundBuildMeshInternal::buildMeshAdjacency(mesh.polys, mesh.npolys, mesh.nverts, nvp))
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Adjacency failed.");
		return false;
	}
	
	// Find portal edges
	if (mesh.borderSize > 0)
	{
		const int w = cset.width;
		const int h = cset.height;
		for (int i = 0; i < mesh.npolys; ++i)
		{
			unsigned short* p = bufferAt(mesh.polys, i, 2 * nvp);
			for (int j = 0; j < nvp; ++j)
			{
				if (p[j] == BTS_GROUND_BUILD_MESH_NULL_IDX) break;
				// Skip connected edges.
				if (p[nvp+j] != BTS_GROUND_BUILD_MESH_NULL_IDX)
					continue;
				int nj = j+1;
				if (nj >= nvp || p[nj] == BTS_GROUND_BUILD_MESH_NULL_IDX) nj = 0;
				const unsigned short* va = bufferAt(mesh.verts, static_cast<int>(p[j]), 3);
				const unsigned short* vb = bufferAt(mesh.verts, static_cast<int>(p[nj]), 3);

				if (static_cast<int>(va[0]) == 0 && static_cast<int>(vb[0]) == 0)
					p[nvp+j] = 0x8000 | 0;
				else if (static_cast<int>(va[2]) == h && static_cast<int>(vb[2]) == h)
					p[nvp+j] = 0x8000 | 1;
				else if (static_cast<int>(va[0]) == w && static_cast<int>(vb[0]) == w)
					p[nvp+j] = 0x8000 | 2;
				else if (static_cast<int>(va[2]) == 0 && static_cast<int>(vb[2]) == 0)
					p[nvp+j] = 0x8000 | 3;
			}
		}
	}

	// Just allocate the mesh flags array. The user is resposible to fill it.
	mesh.flags = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * bufferCount(mesh.npolys), BTS_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.flags)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: Out of memory 'mesh.flags' (%d).", mesh.npolys);
		return false;
	}
	memset(mesh.flags, 0, sizeof(unsigned short) * bufferCount(mesh.npolys));
	
	if (mesh.nverts > 0xffff)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: The resulting mesh has too many vertices %d (max %d). Data can be corrupted.", mesh.nverts, 0xffff);
	}
	if (mesh.npolys > 0xffff)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "btsGroundBuildBuildPolyMesh: The resulting mesh has too many polygons %d (max %d). Data can be corrupted.", mesh.npolys, 0xffff);
	}
	
	return true;
}
