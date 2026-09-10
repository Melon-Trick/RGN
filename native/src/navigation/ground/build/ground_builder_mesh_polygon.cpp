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
#include "ground_builder_mesh_internal.h"

namespace
{
bool uleft(const unsigned short* a, const unsigned short* b, const unsigned short* c)
{
	return (static_cast<int>(b[0]) - static_cast<int>(a[0])) * (static_cast<int>(c[2]) - static_cast<int>(a[2])) -
		   (static_cast<int>(c[0]) - static_cast<int>(a[0])) * (static_cast<int>(b[2]) - static_cast<int>(a[2])) < 0;
}
}

int btsGroundBuildMeshInternal::countPolyVerts(const unsigned short* p, const int nvp)
{
	for (int i = 0; i < nvp; ++i)
		if (p[i] == BTS_GROUND_BUILD_MESH_NULL_IDX)
			return i;
	return nvp;
}

int btsGroundBuildMeshInternal::getPolyMergeValue(unsigned short* pa, unsigned short* pb,
                                                  const unsigned short* verts, int& ea, int& eb,
                                                  const int nvp)
{
	const int na = countPolyVerts(pa, nvp);
	const int nb = countPolyVerts(pb, nvp);

	// If the merged polygon would be too big, do not merge.
	if (na+nb-2 > nvp)
		return -1;

	// Check if the polygons share an edge.
	ea = -1;
	eb = -1;

	for (int i = 0; i < na; ++i)
	{
		unsigned short va0 = pa[i];
		unsigned short va1 = pa[(i+1) % na];
		if (va0 > va1)
			btsGroundBuildSwap(va0, va1);
		for (int j = 0; j < nb; ++j)
		{
			unsigned short vb0 = pb[j];
			unsigned short vb1 = pb[(j+1) % nb];
			if (vb0 > vb1)
				btsGroundBuildSwap(vb0, vb1);
			if (va0 == vb0 && va1 == vb1)
			{
				ea = i;
				eb = j;
				break;
			}
		}
	}

	// No common edge, cannot merge.
	if (ea == -1 || eb == -1)
		return -1;

	// Check to see if the merged polygon would be convex.
	unsigned short va = 0;
	unsigned short vb = 0;
	unsigned short vc = 0;

	va = pa[(ea+na-1) % na];
	vb = pa[ea];
	vc = pb[(eb+2) % nb];
	if (!uleft(bufferAt(verts, va, 3), bufferAt(verts, vb, 3), bufferAt(verts, vc, 3)))
		return -1;

	va = pb[(eb+nb-1) % nb];
	vb = pb[eb];
	vc = pa[(ea+2) % na];
	if (!uleft(bufferAt(verts, va, 3), bufferAt(verts, vb, 3), bufferAt(verts, vc, 3)))
		return -1;

	va = pa[ea];
	vb = pa[(ea+1)%na];

	const unsigned short* vertexA = bufferAt(verts, va, 3);
	const unsigned short* vertexB = bufferAt(verts, vb, 3);
	const int dx = static_cast<int>(vertexA[0]) - static_cast<int>(vertexB[0]);
	const int dy = static_cast<int>(vertexA[2]) - static_cast<int>(vertexB[2]);

	return dx*dx + dy*dy;
}

btsGroundBuildMeshInternal::PolyMergeCandidate
btsGroundBuildMeshInternal::findBestPolyMerge(unsigned short* polygons, int count, const unsigned short* vertices, int nvp) {
    PolyMergeCandidate best;
    for (int j = 0; j < count - 1; ++j) {
        unsigned short* pj = bufferAt(polygons, j, nvp);
        for (int k = j + 1; k < count; ++k) {
            unsigned short* pk = bufferAt(polygons, k, nvp);
            int ea = -1, eb = -1;
            const int value = getPolyMergeValue(pj, pk, vertices, ea, eb, nvp);
            if (value > best.value) best = {value, j, k, ea, eb};
        }
    }
    return best;
}

void btsGroundBuildMeshInternal::mergePolyVerts(unsigned short* pa, unsigned short* pb, int ea, int eb,
                                                unsigned short* tmp, const int nvp)
{
	const int na = countPolyVerts(pa, nvp);
	const int nb = countPolyVerts(pb, nvp);

	// Merge polygons.
	std::memset(tmp, 0xff, sizeof(unsigned short) * bufferCount(nvp));
	int n = 0;
	// Add pa
	for (int i = 0; i < na-1; ++i)
		tmp[n++] = pa[(ea+1+i) % na];
	// Add pb
	for (int i = 0; i < nb-1; ++i)
		tmp[n++] = pb[(eb+1+i) % nb];

	std::memcpy(pa, tmp, sizeof(unsigned short) * bufferCount(nvp));
}
