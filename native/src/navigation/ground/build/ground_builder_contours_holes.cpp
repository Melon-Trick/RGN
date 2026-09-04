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
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ground_builder.h>
#include <ground_builder_allocation.h>
#include <limits>

#include "ground_builder_contours_internal.h"
#include "ground_builder_mesh_internal.h"
namespace btsGroundBuildContoursInternal {
using btsGroundBuildMeshInternal::bufferBytes;
namespace {
std::int64_t calcAreaOfPolygon2D(const int* verts, const int nverts) {
    std::int64_t area = 0;
    for (int i = 0, j = nverts - 1; i < nverts; j = i++) {
        const int* vi = btsGroundBuildMeshInternal::bufferAt(verts, i, 4);
        const int* vj = btsGroundBuildMeshInternal::bufferAt(verts, j, 4);
        area += static_cast<std::int64_t>(vi[0]) * vj[2] - static_cast<std::int64_t>(vj[0]) * vi[2];
    }
    return (area + 1) / 2;
}

using btsGroundBuildMeshInternal::intersect;
using btsGroundBuildMeshInternal::left;
using btsGroundBuildMeshInternal::leftOn;
using btsGroundBuildMeshInternal::next;
using btsGroundBuildMeshInternal::prev;
using btsGroundBuildMeshInternal::vequal;

bool intersectSegContour(const int* d0, const int* d1, int i, int n, const int* verts) {
    // For each edge (k,k+1) of P
    for (int k = 0; k < n; k++) {
        int k1 = next(k, n);
        // Skip edges incident to i.
        if (i == k || i == k1)
            continue;
        const int* p0 = btsGroundBuildMeshInternal::bufferAt(verts, k, 4);
        const int* p1 = btsGroundBuildMeshInternal::bufferAt(verts, k1, 4);
        if (vequal(d0, p0) || vequal(d1, p0) || vequal(d0, p1) || vequal(d1, p1))
            continue;

        if (intersect(d0, d1, p0, p1))
            return true;
    }
    return false;
}

bool inCone(int i, int n, const int* verts, const int* pj) {
    const int* pi = btsGroundBuildMeshInternal::bufferAt(verts, i, 4);
    const int* pi1 = btsGroundBuildMeshInternal::bufferAt(verts, next(i, n), 4);
    const int* pin1 = btsGroundBuildMeshInternal::bufferAt(verts, prev(i, n), 4);

    // If P[i] is a convex vertex [ i+1 left or on (i-1,i) ].
    if (leftOn(pin1, pi, pi1))
        return left(pi, pj, pin1) && left(pj, pi, pi1);
    // Assume (i-1,i,i+1) not collinear.
    // else P[i] is reflex.
    return !(leftOn(pi, pj, pi1) && leftOn(pj, pi, pin1));
}

bool mergeContours(btsGroundBuildContour& ca, btsGroundBuildContour& cb, int ia, int ib) {
    if (ca.nverts > std::numeric_limits<int>::max() - cb.nverts - 2)
        return false;
    const int maxVerts = ca.nverts + cb.nverts + 2;
    int* verts = static_cast<int*>(
        btsGroundBuildAlloc(bufferBytes<int>(maxVerts, 4), BTS_GROUND_BUILD_ALLOC_PERM));
    if (!verts)
        return false;

    int nv = 0;

    // Copy contour A.
    for (int i = 0; i <= ca.nverts; ++i) {
        int* dst = btsGroundBuildMeshInternal::bufferAt(verts, nv, 4);
        const int* src = btsGroundBuildMeshInternal::bufferAt(ca.verts, ((ia + i) % ca.nverts), 4);
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        nv++;
    }

    // Copy contour B
    for (int i = 0; i <= cb.nverts; ++i) {
        int* dst = btsGroundBuildMeshInternal::bufferAt(verts, nv, 4);
        const int* src = btsGroundBuildMeshInternal::bufferAt(cb.verts, ((ib + i) % cb.nverts), 4);
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        nv++;
    }

    btsGroundBuildFree(ca.verts);
    ca.verts = verts;
    ca.nverts = nv;

    btsGroundBuildFree(cb.verts);
    cb.verts = nullptr;
    cb.nverts = 0;

    return true;
}

struct btsGroundBuildContourHole {
    btsGroundBuildContour* contour;
    int minx, minz, leftmost;
};

struct btsGroundBuildContourRegion {
    btsGroundBuildContour* outline;
    btsGroundBuildContourHole* holes;
    int nholes;
};

struct btsGroundBuildPotentialDiagonal {
    int vert;
    std::int64_t dist;
};

// Finds the lowest leftmost vertex of a contour.
void findLeftMostVertex(btsGroundBuildContour* contour, int* minx, int* minz, int* leftmost) {
    *minx = contour->verts[0];
    *minz = contour->verts[2];
    *leftmost = 0;
    for (int i = 1; i < contour->nverts; i++) {
        const int x = contour->verts[i * 4 + 0];
        const int z = contour->verts[i * 4 + 2];
        if (x < *minx || (x == *minx && z < *minz)) {
            *minx = x;
            *minz = z;
            *leftmost = i;
        }
    }
}

int compareHoles(const void* va, const void* vb) {
    const btsGroundBuildContourHole* a = static_cast<const btsGroundBuildContourHole*>(va);
    const btsGroundBuildContourHole* b = static_cast<const btsGroundBuildContourHole*>(vb);
    if (a->minx == b->minx) {
        if (a->minz < b->minz)
            return -1;
        if (a->minz > b->minz)
            return 1;
    } else {
        if (a->minx < b->minx)
            return -1;
        if (a->minx > b->minx)
            return 1;
    }
    return 0;
}

int compareDiagDist(const void* va, const void* vb) {
    const btsGroundBuildPotentialDiagonal* a =
        static_cast<const btsGroundBuildPotentialDiagonal*>(va);
    const btsGroundBuildPotentialDiagonal* b =
        static_cast<const btsGroundBuildPotentialDiagonal*>(vb);
    if (a->dist < b->dist)
        return -1;
    if (a->dist > b->dist)
        return 1;
    return 0;
}

bool mergeRegionHoles(btsGroundBuildContext* ctx, btsGroundBuildContourRegion& region) {
    // Sort holes from left to right.
    for (int i = 0; i < region.nholes; i++)
        findLeftMostVertex(region.holes[i].contour,
                           &region.holes[i].minx,
                           &region.holes[i].minz,
                           &region.holes[i].leftmost);

    qsort(region.holes,
          static_cast<std::size_t>(region.nholes),
          sizeof(btsGroundBuildContourHole),
          compareHoles);

    int maxVerts = region.outline->nverts;
    for (int i = 0; i < region.nholes; i++) {
        const int count = region.holes[i].contour->nverts;
        if (maxVerts > std::numeric_limits<int>::max() - count - 2)
            return false;
        // Each bridge inserts two duplicate endpoints in the growing outline.
        maxVerts += count + 2;
    }

    btsGroundBuildScopedDelete<btsGroundBuildPotentialDiagonal> diags(
        static_cast<btsGroundBuildPotentialDiagonal*>(btsGroundBuildAlloc(
            bufferBytes<btsGroundBuildPotentialDiagonal>(maxVerts), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!diags) {
        ctx->log(BTS_GROUND_BUILD_LOG_WARNING,
                 "mergeRegionHoles: Failed to allocate diags %d.",
                 maxVerts);
        return false;
    }

    btsGroundBuildContour* outline = region.outline;

    // Merge holes into the outline one by one.
    for (int i = 0; i < region.nholes; i++) {
        btsGroundBuildContour* hole = region.holes[i].contour;

        int index = -1;
        int bestVertex = region.holes[i].leftmost;
        for (int iter = 0; iter < hole->nverts; iter++) {
            // Find potential diagonals.
            // The 'best' vertex must be in the cone described by 3 consecutive vertices of the
            // outline.
            // ..o j-1
            //   |
            //   |   * best
            //   |
            // j o-----o j+1
            //         :
            int ndiags = 0;
            const int* corner = btsGroundBuildMeshInternal::bufferAt(hole->verts, bestVertex, 4);
            for (int j = 0; j < outline->nverts; j++) {
                if (inCone(j, outline->nverts, outline->verts, corner)) {
                    const auto dx =
                        static_cast<std::int64_t>(outline->verts[j * 4 + 0]) - corner[0];
                    const auto dz =
                        static_cast<std::int64_t>(outline->verts[j * 4 + 2]) - corner[2];
                    diags[ndiags].vert = j;
                    diags[ndiags].dist = dx * dx + dz * dz;
                    ndiags++;
                }
            }
            // Sort potential diagonals by distance, we want to make the connection as short as
            // possible.
            qsort(diags,
                  static_cast<std::size_t>(ndiags),
                  sizeof(btsGroundBuildPotentialDiagonal),
                  compareDiagDist);

            // Find a diagonal that is not intersecting the outline not the remaining holes.
            index = -1;
            for (int j = 0; j < ndiags; j++) {
                const int* pt =
                    btsGroundBuildMeshInternal::bufferAt(outline->verts, diags[j].vert, 4);
                bool intersect =
                    intersectSegContour(pt, corner, diags[j].vert, outline->nverts, outline->verts);
                for (int k = i; k < region.nholes && !intersect; k++)
                    intersect |= intersectSegContour(pt,
                                                     corner,
                                                     -1,
                                                     region.holes[k].contour->nverts,
                                                     region.holes[k].contour->verts);
                if (!intersect) {
                    index = diags[j].vert;
                    break;
                }
            }
            // If found non-intersecting diagonal, stop looking.
            if (index != -1)
                break;
            // All the potential diagonals for the current vertex were intersecting, try next
            // vertex.
            bestVertex = (bestVertex + 1) % hole->nverts;
        }

        if (index == -1) {
            ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "mergeHoles: Failed to find merge points.");
            return false;
        }
        if (!mergeContours(*region.outline, *hole, index, bestVertex)) {
            ctx->log(BTS_GROUND_BUILD_LOG_WARNING, "mergeHoles: Failed to merge contours.");
            return false;
        }
    }
    return true;
}

} // namespace

bool mergeHoles(btsGroundBuildContext* ctx,
                const btsGroundBuildCompactHeightfield& chf,
                btsGroundBuildContourSet& cset) {
    // Merge holes if needed.
    if (cset.nconts > 0) {
        // Calculate winding of all polygons.
        btsGroundBuildScopedDelete<signed char> winding(
            static_cast<signed char*>(btsGroundBuildAlloc(bufferBytes<signed char>(cset.nconts),
                                                          BTS_GROUND_BUILD_ALLOC_TEMP)));
        if (!winding) {
            ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                     "btsGroundBuildBuildContours: Out of memory 'hole' (%d).",
                     cset.nconts);
            return false;
        }
        int nholes = 0;
        for (int i = 0; i < cset.nconts; ++i) {
            btsGroundBuildContour& cont = cset.conts[i];
            // If the contour is wound backwards, it is a hole.
            winding[i] = calcAreaOfPolygon2D(cont.verts, cont.nverts) < 0 ? -1 : 1;
            if (winding[i] < 0)
                nholes++;
        }

        if (nholes > 0) {
            // Collect outline contour and holes contours per region.
            // We assume that there is one outline and multiple holes.
            const int nregions = chf.maxRegions + 1;
            btsGroundBuildScopedDelete<btsGroundBuildContourRegion> regions(
                static_cast<btsGroundBuildContourRegion*>(
                    btsGroundBuildAlloc(bufferBytes<btsGroundBuildContourRegion>(nregions),
                                        BTS_GROUND_BUILD_ALLOC_TEMP)));
            if (!regions) {
                ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                         "btsGroundBuildBuildContours: Out of memory 'regions' (%d).",
                         nregions);
                return false;
            }
            memset(regions, 0, bufferBytes<btsGroundBuildContourRegion>(nregions));

            btsGroundBuildScopedDelete<btsGroundBuildContourHole> holes(
                static_cast<btsGroundBuildContourHole*>(
                    btsGroundBuildAlloc(bufferBytes<btsGroundBuildContourHole>(cset.nconts),
                                        BTS_GROUND_BUILD_ALLOC_TEMP)));
            if (!holes) {
                ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                         "btsGroundBuildBuildContours: Out of memory 'holes' (%d).",
                         cset.nconts);
                return false;
            }
            memset(holes, 0, bufferBytes<btsGroundBuildContourHole>(cset.nconts));

            for (int i = 0; i < cset.nconts; ++i) {
                btsGroundBuildContour& cont = cset.conts[i];
                // Positively would contours are outlines, negative holes.
                if (winding[i] > 0) {
                    if (regions[cont.reg].outline) {
                        ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                                 "btsGroundBuildBuildContours: Multiple outlines for region %d.",
                                 cont.reg);
                        return false;
                    }
                    regions[cont.reg].outline = &cont;
                } else {
                    regions[cont.reg].nholes++;
                }
            }
            int index = 0;
            for (int i = 0; i < nregions; i++) {
                if (regions[i].nholes > 0) {
                    regions[i].holes = &holes[index];
                    index += regions[i].nholes;
                    regions[i].nholes = 0;
                }
            }
            for (int i = 0; i < cset.nconts; ++i) {
                btsGroundBuildContour& cont = cset.conts[i];
                btsGroundBuildContourRegion& reg = regions[cont.reg];
                if (winding[i] < 0)
                    reg.holes[reg.nholes++].contour = &cont;
            }

            // Finally merge each regions holes into the outline.
            for (int i = 0; i < nregions; i++) {
                btsGroundBuildContourRegion& reg = regions[i];
                if (!reg.nholes)
                    continue;

                if (reg.outline) {
                    if (!mergeRegionHoles(ctx, reg))
                        return false;
                } else {
                    // The region does not have an outline.
                    // This can happen if the contour becaomes selfoverlapping because of
                    // too aggressive simplification settings.
                    ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                             "btsGroundBuildBuildContours: Bad outline for region %d, contour "
                             "simplification is likely too aggressive.",
                             i);
                    return false;
                }
            }
        }
    }

    return true;
}

} // namespace btsGroundBuildContoursInternal
