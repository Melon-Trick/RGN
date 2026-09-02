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
#include <cstring>

#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_mesh_internal.h"

namespace
{
void pushFront(int v, int* arr, int& an)
{
	an++;
	for (int i = an-1; i > 0; --i) arr[i] = arr[i-1];
	arr[0] = v;
}

void pushBack(int v, int* arr, int& an)
{
	arr[an] = v;
	an++;
}
}

bool btsGroundBuildMeshInternal::canRemoveVertex(btsGroundBuildContext* ctx, btsGroundBuildPolyMesh& mesh,
                                                const unsigned short rem)
{
	const int nvp = mesh.nvp;

	// Count number of polygons to remove.
	int numTouchedVerts = 0;
	int numRemainingEdges = 0;
	for (int i = 0; i < mesh.npolys; ++i)
	{
		unsigned short* p = bufferAt(mesh.polys, i, nvp * 2);
		const int nv = countPolyVerts(p, nvp);
		int numRemoved = 0;
		int numVerts = 0;
		for (int j = 0; j < nv; ++j)
		{
			if (p[j] == rem)
			{
				numTouchedVerts++;
				numRemoved++;
			}
			numVerts++;
		}
		if (numRemoved)
		{
			numRemainingEdges += numVerts-(numRemoved+1);
		}
	}

	// There would be too few edges remaining to create a polygon.
	// This can happen for example when a tip of a triangle is marked
	// as deletion, but there are no other polys that share the vertex.
	// In this case, the vertex should not be removed.
	if (numRemainingEdges <= 2)
		return false;

	// Find edges which share the removed vertex.
	const int maxEdges = numTouchedVerts * 2;
	int nedges = 0;
    btsGroundBuildScopedDelete<int> edges(
        static_cast<int*>(btsGroundBuildAlloc(sizeof(int) * bufferCount(maxEdges, 3), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!edges)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "canRemoveVertex: Out of memory 'edges' (%d).", maxEdges*3);
		return false;
	}
	int* const edgeBuffer = edges;

	for (int i = 0; i < mesh.npolys; ++i)
	{
		unsigned short* p = bufferAt(mesh.polys, i, nvp * 2);
		const int nv = countPolyVerts(p, nvp);

		// Collect edges which touches the removed vertex.
		for (int j = 0, k = nv-1; j < nv; k = j++)
		{
			if (p[j] == rem || p[k] == rem)
			{
				// Arrange edge so that a=rem.
				int a = p[j], b = p[k];
				if (b == rem)
					btsGroundBuildSwap(a,b);

				// Check if the edge exists
				bool exists = false;
				for (int m = 0; m < nedges; ++m)
				{
					int* e = bufferAt(edgeBuffer, m, 3);
					if (e[1] == b)
					{
						// Exists, increment vertex share count.
						e[2]++;
						exists = true;
					}
				}
				// Add new edge.
				if (!exists)
				{
					int* e = bufferAt(edgeBuffer, nedges, 3);
					e[0] = a;
					e[1] = b;
					e[2] = 1;
					nedges++;
				}
			}
		}
	}

	// There should be no more than 2 open edges.
	// This catches the case that two non-adjacent polygons
	// share the removed vertex. In that case, do not remove the vertex.
	int numOpenEdges = 0;
	for (int i = 0; i < nedges; ++i)
	{
		if (bufferAt(edgeBuffer, i, 3)[2] < 2)
			numOpenEdges++;
	}
	return numOpenEdges <= 2;
}

bool btsGroundBuildMeshInternal::removeVertex(btsGroundBuildContext* ctx, btsGroundBuildPolyMesh& mesh,
                                             const unsigned short rem, const int maxTris)
{
	const int nvp = mesh.nvp;

	// Count number of polygons to remove.
	int numRemovedVerts = 0;
	for (int i = 0; i < mesh.npolys; ++i)
	{
		unsigned short* p = bufferAt(mesh.polys, i, nvp * 2);
		const int nv = countPolyVerts(p, nvp);
		for (int j = 0; j < nv; ++j)
		{
			if (p[j] == rem)
				numRemovedVerts++;
		}
	}

	int nedges = 0;
    btsGroundBuildScopedDelete<int> edges(
        static_cast<int*>(btsGroundBuildAlloc(
            sizeof(int) * bufferCount(numRemovedVerts, nvp, 4), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!edges)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'edges' (%d).", numRemovedVerts*nvp*4);
		return false;
	}
	int* const edgeBuffer = edges;

	int nhole = 0;
    btsGroundBuildScopedDelete<int> hole(
        static_cast<int*>(btsGroundBuildAlloc(
            sizeof(int) * bufferCount(numRemovedVerts, nvp), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!hole)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'hole' (%d).", numRemovedVerts*nvp);
		return false;
	}

	int nhreg = 0;
    btsGroundBuildScopedDelete<int> hreg(
        static_cast<int*>(btsGroundBuildAlloc(
            sizeof(int) * bufferCount(numRemovedVerts, nvp), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!hreg)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'hreg' (%d).", numRemovedVerts*nvp);
		return false;
	}

	int nharea = 0;
    btsGroundBuildScopedDelete<int> harea(
        static_cast<int*>(btsGroundBuildAlloc(
            sizeof(int) * bufferCount(numRemovedVerts, nvp), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!harea)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'harea' (%d).", numRemovedVerts*nvp);
		return false;
	}

	for (int i = 0; i < mesh.npolys; ++i)
	{
		unsigned short* p = bufferAt(mesh.polys, i, nvp * 2);
		const int nv = countPolyVerts(p, nvp);
		bool hasRem = false;
		for (int j = 0; j < nv; ++j)
			if (p[j] == rem) hasRem = true;
		if (hasRem)
		{
			// Collect edges which does not touch the removed vertex.
			for (int j = 0, k = nv-1; j < nv; k = j++)
			{
				if (p[j] != rem && p[k] != rem)
				{
					int* e = bufferAt(edgeBuffer, nedges, 4);
					e[0] = p[k];
					e[1] = p[j];
					e[2] = mesh.regs[i];
					e[3] = mesh.areas[i];
					nedges++;
				}
			}
			// Remove the polygon.
			unsigned short* p2 = bufferAt(mesh.polys, mesh.npolys - 1, nvp * 2);
			if (p != p2)
				std::memcpy(p, p2, sizeof(unsigned short) * bufferCount(nvp));
			std::memset(bufferAt(p, 1, nvp), 0xff, sizeof(unsigned short) * bufferCount(nvp));
			mesh.regs[i] = mesh.regs[mesh.npolys-1];
			mesh.areas[i] = mesh.areas[mesh.npolys-1];
			mesh.npolys--;
			--i;
		}
	}

	// Remove vertex.
	for (int i = static_cast<int>(rem); i < mesh.nverts - 1; ++i)
	{
		unsigned short* vertex = bufferAt(mesh.verts, i, 3);
		const unsigned short* nextVertex = bufferAt(mesh.verts, i + 1, 3);
		vertex[0] = nextVertex[0];
		vertex[1] = nextVertex[1];
		vertex[2] = nextVertex[2];
	}
	mesh.nverts--;

	// Adjust indices to match the removed vertex layout.
	for (int i = 0; i < mesh.npolys; ++i)
	{
		unsigned short* p = bufferAt(mesh.polys, i, nvp * 2);
		const int nv = countPolyVerts(p, nvp);
		for (int j = 0; j < nv; ++j)
			if (p[j] > rem) p[j]--;
	}
	for (int i = 0; i < nedges; ++i)
	{
		int* edge = bufferAt(edgeBuffer, i, 4);
		if (edge[0] > rem) edge[0]--;
		if (edge[1] > rem) edge[1]--;
	}

	if (nedges == 0)
		return true;

	// Start with one vertex, keep appending connected
	// segments to the start and end of the hole.
	pushBack(edges[0], hole, nhole);
	pushBack(edges[2], hreg, nhreg);
	pushBack(edges[3], harea, nharea);

	while (nedges)
	{
		bool match = false;

		for (int i = 0; i < nedges; ++i)
		{
			int* edge = bufferAt(edgeBuffer, i, 4);
			const int ea = edge[0];
			const int eb = edge[1];
			const int r = edge[2];
			const int a = edge[3];
			bool add = false;
			if (hole[0] == eb)
			{
				// The segment matches the beginning of the hole boundary.
				pushFront(ea, hole, nhole);
				pushFront(r, hreg, nhreg);
				pushFront(a, harea, nharea);
				add = true;
			}
			else if (hole[nhole-1] == ea)
			{
				// The segment matches the end of the hole boundary.
				pushBack(eb, hole, nhole);
				pushBack(r, hreg, nhreg);
				pushBack(a, harea, nharea);
				add = true;
			}
			if (add)
			{
				// The edge segment was added, remove it.
				const int* lastEdge = bufferAt(edgeBuffer, nedges - 1, 4);
				edge[0] = lastEdge[0];
				edge[1] = lastEdge[1];
				edge[2] = lastEdge[2];
				edge[3] = lastEdge[3];
				--nedges;
				match = true;
				--i;
			}
		}

		if (!match)
			break;
	}

    btsGroundBuildScopedDelete<int> tris(static_cast<int*>(
        btsGroundBuildAlloc(sizeof(int) * bufferCount(nhole, 3), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!tris)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'tris' (%d).", nhole*3);
		return false;
	}

    btsGroundBuildScopedDelete<int> tverts(static_cast<int*>(
        btsGroundBuildAlloc(sizeof(int) * bufferCount(nhole, 4), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!tverts)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'tverts' (%d).", nhole*4);
		return false;
	}

    btsGroundBuildScopedDelete<int> thole(static_cast<int*>(
        btsGroundBuildAlloc(sizeof(int) * bufferCount(nhole), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!thole)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: Out of memory 'thole' (%d).", nhole);
		return false;
	}

	// Generate temp vertex array for triangulation.
	for (int i = 0; i < nhole; ++i)
	{
		const int pi = hole[i];
		int* temporaryVertex = bufferAt(static_cast<int*>(tverts), i, 4);
		const unsigned short* meshVertex = bufferAt(mesh.verts, pi, 3);
		temporaryVertex[0] = meshVertex[0];
		temporaryVertex[1] = meshVertex[1];
		temporaryVertex[2] = meshVertex[2];
		temporaryVertex[3] = 0;
		thole[i] = i;
	}

	// Triangulate the hole.
	int ntris = triangulate(nhole, &tverts[0], &thole[0], tris);
	if (ntris < 0)
	{
		ntris = -ntris;
		ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "removeVertex: triangulate() returned bad results.");
	}

	// Merge the hole triangles back to polygons.
    btsGroundBuildScopedDelete<unsigned short> polys(static_cast<unsigned short*>(
        btsGroundBuildAlloc(sizeof(unsigned short) * bufferCount(ntris + 1, nvp), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!polys)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "removeVertex: Out of memory 'polys' (%d).", (ntris+1)*nvp);
		return false;
	}
    btsGroundBuildScopedDelete<unsigned short> pregs(
        static_cast<unsigned short*>(
            btsGroundBuildAlloc(sizeof(unsigned short) * bufferCount(ntris), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!pregs)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "removeVertex: Out of memory 'pregs' (%d).", ntris);
		return false;
	}
    btsGroundBuildScopedDelete<unsigned char> pareas(
        static_cast<unsigned char*>(
            btsGroundBuildAlloc(sizeof(unsigned char) * bufferCount(ntris), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!pareas)
	{
		ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "removeVertex: Out of memory 'pareas' (%d).", ntris);
		return false;
	}

	unsigned short* const polygonBuffer = polys;
	unsigned short* tmpPoly = bufferAt(polygonBuffer, ntris, nvp);

	// Build initial polygons.
	int npolys = 0;
	std::memset(polygonBuffer, 0xff, sizeof(unsigned short) * bufferCount(ntris, nvp));
	for (int j = 0; j < ntris; ++j)
	{
		int* t = bufferAt(static_cast<int*>(tris), j, 3);
		if (t[0] != t[1] && t[0] != t[2] && t[1] != t[2])
		{
			unsigned short* polygon = bufferAt(polygonBuffer, npolys, nvp);
            polygon[0] = static_cast<unsigned short>(hole[t[0]]);
            polygon[1] = static_cast<unsigned short>(hole[t[1]]);
            polygon[2] = static_cast<unsigned short>(hole[t[2]]);

            // If this polygon covers multiple region types then
			// mark it as such
			if (hreg[t[0]] != hreg[t[1]] || hreg[t[1]] != hreg[t[2]])
				pregs[npolys] = BTS_GROUND_BUILD_MULTIPLE_REGS;
			else
                pregs[npolys] = static_cast<unsigned short>(hreg[t[0]]);

            pareas[npolys] = static_cast<unsigned char>(harea[t[0]]);
            npolys++;
		}
	}
	if (!npolys)
		return true;

	// Merge polygons.
	if (nvp > 3)
	{
		for (;;)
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
					int ea = -1;
					int eb = -1;
					int v = getPolyMergeValue(pj, pk, mesh.verts, ea, eb, nvp);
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
				mergePolyVerts(pa, pb, bestEa, bestEb, tmpPoly, nvp);
				if (pregs[bestPa] != pregs[bestPb])
					pregs[bestPa] = BTS_GROUND_BUILD_MULTIPLE_REGS;

				unsigned short* last = bufferAt(polygonBuffer, npolys - 1, nvp);
				if (pb != last)
					std::memcpy(pb, last, sizeof(unsigned short) * bufferCount(nvp));
				pregs[bestPb] = pregs[npolys-1];
				pareas[bestPb] = pareas[npolys-1];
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
	for (int i = 0; i < npolys; ++i)
	{
		if (mesh.npolys >= maxTris) break;
		unsigned short* p = bufferAt(mesh.polys, mesh.npolys, nvp * 2);
		std::memset(p, 0xff, sizeof(unsigned short) * bufferCount(nvp, 2));
		for (int j = 0; j < nvp; ++j)
			p[j] = bufferAt(polygonBuffer, i, nvp)[j];
		mesh.regs[mesh.npolys] = pregs[i];
		mesh.areas[mesh.npolys] = pareas[i];
		mesh.npolys++;
		if (mesh.npolys > maxTris)
		{
			ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "removeVertex: Too many polygons %d (max:%d).", mesh.npolys, maxTris);
			return false;
		}
	}

	return true;
}
