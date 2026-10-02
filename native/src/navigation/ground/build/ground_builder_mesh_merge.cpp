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
#include <cmath>
#include <cstring>

#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"
#include "ground_builder_mesh_internal.h"

namespace
{
using rgnGroundBuildMeshInternal::bufferAt;
using rgnGroundBuildMeshInternal::bufferCount;
}

/// @see rgnGroundBuildAllocPolyMesh, rgnGroundBuildPolyMesh
bool rgnGroundBuildMergePolyMeshes(rgnGroundBuildContext* ctx, rgnGroundBuildPolyMesh** meshes, const int nmeshes, rgnGroundBuildPolyMesh& mesh)
{
	rgnGroundBuildAssert(ctx);

	if (!nmeshes || !meshes)
		return true;

	rgnGroundBuildScopedTimer timer(ctx, RGN_GROUND_BUILD_TIMER_MERGE_POLYMESH);

	mesh.nvp = meshes[0]->nvp;
	mesh.cs = meshes[0]->cs;
	mesh.ch = meshes[0]->ch;
	rgnGroundBuildVcopy(mesh.bmin, meshes[0]->bmin);
	rgnGroundBuildVcopy(mesh.bmax, meshes[0]->bmax);

	int maxVerts = 0;
	int maxPolys = 0;
	int maxVertsPerMesh = 0;
	for (int i = 0; i < nmeshes; ++i)
	{
		rgnGroundBuildVmin(mesh.bmin, meshes[i]->bmin);
		rgnGroundBuildVmax(mesh.bmax, meshes[i]->bmax);
		maxVertsPerMesh = rgnGroundBuildMax(maxVertsPerMesh, meshes[i]->nverts);
		maxVerts += meshes[i]->nverts;
		maxPolys += meshes[i]->npolys;
	}

	mesh.nverts = 0;
	mesh.verts = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(maxVerts, 3), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.verts)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'mesh.verts' (%d).", maxVerts*3);
		return false;
	}

	mesh.npolys = 0;
	mesh.polys = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(maxPolys, 2, mesh.nvp), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.polys)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'mesh.polys' (%d).", maxPolys*2*mesh.nvp);
		return false;
	}
	std::memset(mesh.polys, 0xff, sizeof(unsigned short) * bufferCount(maxPolys, 2, mesh.nvp));

	mesh.regs = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(maxPolys), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.regs)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'mesh.regs' (%d).", maxPolys);
		return false;
	}
	std::memset(mesh.regs, 0, sizeof(unsigned short) * bufferCount(maxPolys));

	mesh.areas = static_cast<unsigned char*>(rgnGroundBuildAlloc(
		sizeof(unsigned char) * bufferCount(maxPolys), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.areas)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'mesh.areas' (%d).", maxPolys);
		return false;
	}
	std::memset(mesh.areas, 0, sizeof(unsigned char) * bufferCount(maxPolys));

	mesh.flags = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(maxPolys), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!mesh.flags)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'mesh.flags' (%d).", maxPolys);
		return false;
	}
	std::memset(mesh.flags, 0, sizeof(unsigned short) * bufferCount(maxPolys));

    rgnGroundBuildScopedDelete<int> nextVert(static_cast<int*>(
		rgnGroundBuildAlloc(sizeof(int) * bufferCount(maxVerts), RGN_GROUND_BUILD_ALLOC_TEMP)));
    if (!nextVert)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'nextVert' (%d).", maxVerts);
		return false;
	}
	std::memset(nextVert, 0, sizeof(int) * bufferCount(maxVerts));

    rgnGroundBuildScopedDelete<int> firstVert(
	    static_cast<int*>(rgnGroundBuildAlloc(sizeof(int) * bufferCount(rgnGroundBuildMeshInternal::vertexBucketCount),
	                                          RGN_GROUND_BUILD_ALLOC_TEMP)));
    if (!firstVert)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'firstVert' (%d).",
		         rgnGroundBuildMeshInternal::vertexBucketCount);
		return false;
	}
	for (int i = 0; i < rgnGroundBuildMeshInternal::vertexBucketCount; ++i)
		firstVert[i] = -1;

    rgnGroundBuildScopedDelete<unsigned short> vremap(static_cast<unsigned short*>(
        rgnGroundBuildAlloc(sizeof(unsigned short) * bufferCount(maxVertsPerMesh), RGN_GROUND_BUILD_ALLOC_PERM)));
    if (!vremap)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Out of memory 'vremap' (%d).", maxVertsPerMesh);
		return false;
	}
	std::memset(vremap, 0, sizeof(unsigned short) * bufferCount(maxVertsPerMesh));

	for (int i = 0; i < nmeshes; ++i)
	{
		const rgnGroundBuildPolyMesh* pmesh = meshes[i];

		const unsigned short ox = static_cast<unsigned short>(std::floor((pmesh->bmin[0]-mesh.bmin[0])/mesh.cs+0.5f));
		const unsigned short oz = static_cast<unsigned short>(std::floor((pmesh->bmin[2]-mesh.bmin[2])/mesh.cs+0.5f));

		const bool isMinX = (ox == 0);
		const bool isMinZ = (oz == 0);
		const bool isMaxX = (static_cast<unsigned short>(
			std::floor((mesh.bmax[0] - pmesh->bmax[0]) / mesh.cs + 0.5f))) == 0;
		const bool isMaxZ = (static_cast<unsigned short>(
			std::floor((mesh.bmax[2] - pmesh->bmax[2]) / mesh.cs + 0.5f))) == 0;
		const bool isOnBorder = (isMinX || isMinZ || isMaxX || isMaxZ);

		for (int j = 0; j < pmesh->nverts; ++j)
		{
			const unsigned short* v = bufferAt(pmesh->verts, j, 3);
			vremap[j] = rgnGroundBuildMeshInternal::addVertex(v[0]+ox, v[1], v[2]+oz,
								  mesh.verts, firstVert, nextVert, mesh.nverts);
		}

		for (int j = 0; j < pmesh->npolys; ++j)
		{
			unsigned short* tgt = bufferAt(mesh.polys, mesh.npolys, 2 * mesh.nvp);
			const unsigned short* src = bufferAt(pmesh->polys, j, 2 * mesh.nvp);
			mesh.regs[mesh.npolys] = pmesh->regs[j];
			mesh.areas[mesh.npolys] = pmesh->areas[j];
			mesh.flags[mesh.npolys] = pmesh->flags[j];
			mesh.npolys++;
			for (int k = 0; k < mesh.nvp; ++k)
			{
				if (src[k] == RGN_GROUND_BUILD_MESH_NULL_IDX) break;
				tgt[k] = vremap[src[k]];
			}

			if (isOnBorder)
			{
				for (int k = mesh.nvp; k < mesh.nvp * 2; ++k)
				{
					if (src[k] & 0x8000 && src[k] != 0xffff)
					{
						unsigned short dir = src[k] & 0xf;
						switch (dir)
						{
							case 0: // Portal x-
								if (isMinX)
									tgt[k] = src[k];
								break;
							case 1: // Portal z+
								if (isMaxZ)
									tgt[k] = src[k];
								break;
							case 2: // Portal x+
								if (isMaxX)
									tgt[k] = src[k];
								break;
							case 3: // Portal z-
								if (isMinZ)
									tgt[k] = src[k];
								break;
							default:
								break;
						}
					}
				}
			}
		}
	}

	// Calculate adjacency.
	if (!rgnGroundBuildMeshInternal::buildMeshAdjacency(mesh.polys, mesh.npolys, mesh.nverts, mesh.nvp))
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: Adjacency failed.");
		return false;
	}

	if (mesh.nverts > 0xffff)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: The resulting mesh has too many vertices %d (max %d). Data can be corrupted.", mesh.nverts, 0xffff);
	}
	if (mesh.npolys > 0xffff)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildMergePolyMeshes: The resulting mesh has too many polygons %d (max %d). Data can be corrupted.", mesh.npolys, 0xffff);
	}

	return true;
}

bool rgnGroundBuildCopyPolyMesh(rgnGroundBuildContext* ctx, const rgnGroundBuildPolyMesh& src, rgnGroundBuildPolyMesh& dst)
{
	rgnGroundBuildAssert(ctx);

	// Destination must be empty.
	rgnGroundBuildAssert(dst.verts == nullptr);
	rgnGroundBuildAssert(dst.polys == nullptr);
	rgnGroundBuildAssert(dst.regs == nullptr);
	rgnGroundBuildAssert(dst.areas == nullptr);
	rgnGroundBuildAssert(dst.flags == nullptr);

	dst.nverts = src.nverts;
	dst.npolys = src.npolys;
	dst.maxpolys = src.npolys;
	dst.nvp = src.nvp;
	rgnGroundBuildVcopy(dst.bmin, src.bmin);
	rgnGroundBuildVcopy(dst.bmax, src.bmax);
	dst.cs = src.cs;
	dst.ch = src.ch;
	dst.borderSize = src.borderSize;
	dst.maxEdgeError = src.maxEdgeError;

	dst.verts = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(src.nverts, 3), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dst.verts)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildCopyPolyMesh: Out of memory 'dst.verts' (%d).", src.nverts*3);
		return false;
	}
	std::memcpy(dst.verts, src.verts, sizeof(unsigned short) * bufferCount(src.nverts, 3));

	dst.polys = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(src.npolys, 2, src.nvp), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dst.polys)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildCopyPolyMesh: Out of memory 'dst.polys' (%d).", src.npolys*2*src.nvp);
		return false;
	}
	std::memcpy(dst.polys, src.polys, sizeof(unsigned short) * bufferCount(src.npolys, 2, src.nvp));

	dst.regs = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(src.npolys), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dst.regs)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildCopyPolyMesh: Out of memory 'dst.regs' (%d).", src.npolys);
		return false;
	}
	std::memcpy(dst.regs, src.regs, sizeof(unsigned short) * bufferCount(src.npolys));

	dst.areas = static_cast<unsigned char*>(rgnGroundBuildAlloc(
		sizeof(unsigned char) * bufferCount(src.npolys), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dst.areas)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildCopyPolyMesh: Out of memory 'dst.areas' (%d).", src.npolys);
		return false;
	}
	std::memcpy(dst.areas, src.areas, sizeof(unsigned char) * bufferCount(src.npolys));

	dst.flags = static_cast<unsigned short*>(rgnGroundBuildAlloc(
		sizeof(unsigned short) * bufferCount(src.npolys), RGN_GROUND_BUILD_ALLOC_PERM));
	if (!dst.flags)
	{
		ctx->log(RGN_GROUND_BUILD_LOG_ERROR, "rgnGroundBuildCopyPolyMesh: Out of memory 'dst.flags' (%d).", src.npolys);
		return false;
	}
	std::memcpy(dst.flags, src.flags, sizeof(unsigned short) * bufferCount(src.npolys));

	return true;
}
