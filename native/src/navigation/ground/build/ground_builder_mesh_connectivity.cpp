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
#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_mesh_internal.h"

namespace
{

struct btsGroundBuildEdge
{
	unsigned short vert[2];
	unsigned short polyEdge[2];
	unsigned short poly[2];
};

}  // namespace

bool btsGroundBuildMeshInternal::buildMeshAdjacency(unsigned short* polys, const int npolys,
                                                    const int nverts, const int vertsPerPoly)
{
	// Based on code by Eric Lengyel from:
	// https://web.archive.org/web/20080704083314/http://www.terathon.com/code/edges.php

	const int maxEdgeCount = npolys * vertsPerPoly;
	unsigned short* firstEdge = static_cast<unsigned short*>(btsGroundBuildAlloc(
	    sizeof(unsigned short) * (bufferCount(nverts) + bufferCount(maxEdgeCount)), BTS_GROUND_BUILD_ALLOC_TEMP));
	if (!firstEdge)
		return false;
	unsigned short* nextEdge = firstEdge + nverts;
	int edgeCount = 0;

	btsGroundBuildEdge* edges = static_cast<btsGroundBuildEdge*>(btsGroundBuildAlloc(
	    sizeof(btsGroundBuildEdge) * bufferCount(maxEdgeCount), BTS_GROUND_BUILD_ALLOC_TEMP));
	if (!edges)
	{
		btsGroundBuildFree(firstEdge);
		return false;
	}

	for (int i = 0; i < nverts; i++)
		firstEdge[i] = BTS_GROUND_BUILD_MESH_NULL_IDX;

	for (int i = 0; i < npolys; ++i)
	{
		unsigned short* t = bufferAt(polys, i, vertsPerPoly * 2);
		for (int j = 0; j < vertsPerPoly; ++j)
		{
			if (t[j] == BTS_GROUND_BUILD_MESH_NULL_IDX) break;
			unsigned short v0 = t[j];
			unsigned short v1 = (j+1 >= vertsPerPoly || t[j+1] == BTS_GROUND_BUILD_MESH_NULL_IDX) ? t[0] : t[j+1];
			if (v0 < v1)
			{
				btsGroundBuildEdge& edge = edges[edgeCount];
				edge.vert[0] = v0;
				edge.vert[1] = v1;
				edge.poly[0] = static_cast<unsigned short>(i);
				edge.polyEdge[0] = static_cast<unsigned short>(j);
				edge.poly[1] = static_cast<unsigned short>(i);
				edge.polyEdge[1] = 0;
				// Insert edge
				nextEdge[edgeCount] = firstEdge[v0];
				firstEdge[v0] = static_cast<unsigned short>(edgeCount);
				edgeCount++;
			}
		}
	}

	for (int i = 0; i < npolys; ++i)
	{
		unsigned short* t = bufferAt(polys, i, vertsPerPoly * 2);
		for (int j = 0; j < vertsPerPoly; ++j)
		{
			if (t[j] == BTS_GROUND_BUILD_MESH_NULL_IDX) break;
			unsigned short v0 = t[j];
			unsigned short v1 = (j+1 >= vertsPerPoly || t[j+1] == BTS_GROUND_BUILD_MESH_NULL_IDX) ? t[0] : t[j+1];
			if (v0 > v1)
			{
				for (unsigned short e = firstEdge[v1]; e != BTS_GROUND_BUILD_MESH_NULL_IDX; e = nextEdge[e])
				{
					btsGroundBuildEdge& edge = edges[e];
					if (edge.vert[1] == v0 && edge.poly[0] == edge.poly[1])
					{
						edge.poly[1] = static_cast<unsigned short>(i);
						edge.polyEdge[1] = static_cast<unsigned short>(j);
						break;
					}
				}
			}
		}
	}

	// Store adjacency
	for (int i = 0; i < edgeCount; ++i)
	{
		const btsGroundBuildEdge& e = edges[i];
		if (e.poly[0] != e.poly[1])
		{
			unsigned short* p0 = bufferAt(polys, static_cast<int>(e.poly[0]), vertsPerPoly * 2);
			unsigned short* p1 = bufferAt(polys, static_cast<int>(e.poly[1]), vertsPerPoly * 2);
			p0[vertsPerPoly + e.polyEdge[0]] = e.poly[1];
			p1[vertsPerPoly + e.polyEdge[1]] = e.poly[0];
		}
	}

	btsGroundBuildFree(firstEdge);
	btsGroundBuildFree(edges);

	return true;
}


namespace
{

int computeVertexHash(unsigned short x, unsigned short y, unsigned short z)
{
	const unsigned int h1 = 0x8da6b343; // Large multiplicative constants;
	const unsigned int h2 = 0xd8163841; // here arbitrarily chosen primes
	const unsigned int h3 = 0xcb1ab31f;
	const unsigned int n = h1 * static_cast<unsigned int>(x) + h2 * static_cast<unsigned int>(y)
	                     + h3 * static_cast<unsigned int>(z);
	return static_cast<int>(n & static_cast<unsigned int>(btsGroundBuildMeshInternal::vertexBucketCount - 1));
}

}  // namespace

unsigned short btsGroundBuildMeshInternal::addVertex(unsigned short x, unsigned short y, unsigned short z,
                                                     unsigned short* verts, int* firstVert, int* nextVert, int& nv)
{
	int bucket = computeVertexHash(x, 0, z);
	int i = firstVert[bucket];

	while (i != -1)
	{
		const unsigned short* v = bufferAt(verts, i, 3);
		if (v[0] == x && (btsGroundBuildAbs(v[1] - y) <= 2) && v[2] == z)
			return static_cast<unsigned short>(i);
		i = nextVert[i]; // next
	}

	// Could not find, create new.
	i = nv; nv++;
	unsigned short* v = bufferAt(verts, i, 3);
	v[0] = x;
	v[1] = y;
	v[2] = z;
	nextVert[i] = firstVert[bucket];
	firstVert[bucket] = i;

	return static_cast<unsigned short>(i);
}
