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
#include <cstdlib>
#include <cstring>
#include <ground_builder.h>
#include <ground_builder_allocation.h>
#include <limits>

#include "ground_builder_assertions.h"
#include "ground_builder_contours_internal.h"
#include "ground_builder_mesh_internal.h"
namespace btsGroundBuildContoursInternal {
using btsGroundBuildMeshInternal::bufferBytes;
/// @par
///
/// The raw contours will match the region outlines exactly. The @p maxError and @p maxEdgeLen
/// parameters control how closely the simplified contours will match the raw contours.
///
/// Simplified contours are generated such that the vertices for portals between areas match up.
/// (They are considered mandatory vertices.)
///
/// Setting @p maxEdgeLength to zero will disabled the edge length feature.
///
/// See the #btsGroundBuildConfig documentation for more information on the configuration
/// parameters.
///
/// @see btsGroundBuildAllocContourSet, btsGroundBuildCompactHeightfield, btsGroundBuildContourSet,
/// btsGroundBuildConfig
namespace {
bool buildContours(btsGroundBuildContext* ctx,
                   const btsGroundBuildCompactHeightfield& chf,
                   const float maxError,
                   const int maxEdgeLen,
                   btsGroundBuildContourSet& cset,
                   const int buildFlags) {
    btsGroundBuildAssert(ctx);

    const int w = chf.width;
    const int h = chf.height;
    const int borderSize = chf.borderSize;

    btsGroundBuildScopedTimer timer(ctx, BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS);

    btsGroundBuildVcopy(cset.bmin, chf.bmin);
    btsGroundBuildVcopy(cset.bmax, chf.bmax);
    if (borderSize > 0) {
        // If the heightfield was build with bordersize, remove the offset.
        const float pad = static_cast<float>(borderSize) * chf.cs;
        cset.bmin[0] += pad;
        cset.bmin[2] += pad;
        cset.bmax[0] -= pad;
        cset.bmax[2] -= pad;
    }
    cset.cs = chf.cs;
    cset.ch = chf.ch;
    cset.width = chf.width - chf.borderSize * 2;
    cset.height = chf.height - chf.borderSize * 2;
    cset.borderSize = chf.borderSize;
    cset.maxError = maxError;

    int maxContours = btsGroundBuildMax(static_cast<int>(chf.maxRegions), 8);
    cset.conts = static_cast<btsGroundBuildContour*>(btsGroundBuildAlloc(
        bufferBytes<btsGroundBuildContour>(maxContours), BTS_GROUND_BUILD_ALLOC_PERM));
    if (!cset.conts)
        return false;
    cset.nconts = 0;

    btsGroundBuildScopedDelete<unsigned char> flags(static_cast<unsigned char*>(btsGroundBuildAlloc(
        bufferBytes<unsigned char>(chf.spanCount), BTS_GROUND_BUILD_ALLOC_TEMP)));
    if (!flags) {
        ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                 "btsGroundBuildBuildContours: Out of memory 'flags' (%d).",
                 chf.spanCount);
        return false;
    }

    ctx->startTimer(BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS_TRACE);

    // Mark boundaries.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const btsGroundBuildCompactCell& c = chf.cells[x + y * w];
            for (int i = static_cast<int>(c.index), ni = (c.index + c.count); i < ni; ++i) {
                unsigned char res = 0;
                const btsGroundBuildCompactSpan& s = chf.spans[i];
                if (!chf.spans[i].reg || (chf.spans[i].reg & BTS_GROUND_BUILD_BORDER_REG)) {
                    flags[i] = 0;
                    continue;
                }
                for (int dir = 0; dir < 4; ++dir) {
                    unsigned short r = 0;
                    if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED) {
                        const int ax = x + btsGroundBuildGetDirOffsetX(dir);
                        const int ay = y + btsGroundBuildGetDirOffsetZ(dir);
                        const int ai = static_cast<int>(chf.cells[ax + ay * w].index)
                                       + btsGroundBuildGetCon(s, dir);
                        r = chf.spans[ai].reg;
                    }
                    if (r == chf.spans[i].reg)
                        res |= (1 << dir);
                }
                flags[i] = res ^ 0xf; // Inverse, mark non connected edges.
            }
        }
    }

    ctx->stopTimer(BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS_TRACE);

    btsGroundBuildTempVector<int> verts;
    btsGroundBuildTempVector<int> simplified;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const btsGroundBuildCompactCell& c = chf.cells[x + y * w];
            for (int i = static_cast<int>(c.index), ni = (c.index + c.count); i < ni; ++i) {
                if (flags[i] == 0 || flags[i] == 0xf) {
                    flags[i] = 0;
                    continue;
                }
                const unsigned short reg = chf.spans[i].reg;
                if (!reg || (reg & BTS_GROUND_BUILD_BORDER_REG))
                    continue;
                const unsigned char area = chf.areas[i];

                verts.clear();
                simplified.clear();

                ctx->startTimer(BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS_TRACE);
                const bool closed = walkContour(x, y, i, chf, flags, verts);
                ctx->stopTimer(BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS_TRACE);
                if (!closed) {
                    ctx->log(BTS_GROUND_BUILD_LOG_ERROR, "Ground contour did not close.");
                    return false;
                }

                ctx->startTimer(BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS_SIMPLIFY);
                const bool simplifiedOk =
                    simplifyContour(verts, simplified, maxError, maxEdgeLen, buildFlags);
                removeDegenerateSegments(simplified);
                ctx->stopTimer(BTS_GROUND_BUILD_TIMER_BUILD_CONTOURS_SIMPLIFY);
                if (!simplifiedOk)
                    return false;

                // Store region->contour remap info.
                // Create contour.
                if (simplified.size() / 4 >= 3) {
                    if (cset.nconts >= maxContours) {
                        // Allocate more contours.
                        // This happens when a region has holes.
                        const int oldMax = maxContours;
                        if (maxContours > std::numeric_limits<int>::max() / 2)
                            return false;
                        maxContours *= 2;
                        btsGroundBuildContour* newConts = static_cast<btsGroundBuildContour*>(
                            btsGroundBuildAlloc(bufferBytes<btsGroundBuildContour>(maxContours),
                                                BTS_GROUND_BUILD_ALLOC_PERM));
                        if (newConts == nullptr)
                            return false;
                        for (int j = 0; j < cset.nconts; ++j) {
                            newConts[j] = cset.conts[j];
                            // Reset source pointers to prevent data deletion.
                            cset.conts[j].verts = nullptr;
                            cset.conts[j].rverts = nullptr;
                        }
                        btsGroundBuildFree(cset.conts);
                        cset.conts = newConts;

                        ctx->log(
                            BTS_GROUND_BUILD_LOG_WARNING,
                            "btsGroundBuildBuildContours: Expanding max contours from %d to %d.",
                            oldMax,
                            maxContours);
                    }

                    btsGroundBuildContour* cont = &cset.conts[cset.nconts++];
                    *cont = {}; // Keep both pointers safe for cleanup on allocation failure.

                    cont->nverts = static_cast<int>(simplified.size()) / 4;
                    cont->verts = static_cast<int*>(btsGroundBuildAlloc(
                        bufferBytes<int>(cont->nverts, 4), BTS_GROUND_BUILD_ALLOC_PERM));
                    if (!cont->verts) {
                        ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                                 "btsGroundBuildBuildContours: Out of memory 'verts' (%d).",
                                 cont->nverts);
                        return false;
                    }
                    memcpy(cont->verts, &simplified[0], bufferBytes<int>(cont->nverts, 4));
                    if (borderSize > 0) {
                        // If the heightfield was build with bordersize, remove the offset.
                        for (int j = 0; j < cont->nverts; ++j) {
                            int* v = btsGroundBuildMeshInternal::bufferAt(cont->verts, j, 4);
                            v[0] -= borderSize;
                            v[2] -= borderSize;
                        }
                    }

                    cont->nrverts = static_cast<int>(verts.size()) / 4;
                    cont->rverts = static_cast<int*>(btsGroundBuildAlloc(
                        bufferBytes<int>(cont->nrverts, 4), BTS_GROUND_BUILD_ALLOC_PERM));
                    if (!cont->rverts) {
                        ctx->log(BTS_GROUND_BUILD_LOG_ERROR,
                                 "btsGroundBuildBuildContours: Out of memory 'rverts' (%d).",
                                 cont->nrverts);
                        return false;
                    }
                    memcpy(cont->rverts, &verts[0], bufferBytes<int>(cont->nrverts, 4));
                    if (borderSize > 0) {
                        // If the heightfield was build with bordersize, remove the offset.
                        for (int j = 0; j < cont->nrverts; ++j) {
                            int* v = btsGroundBuildMeshInternal::bufferAt(cont->rverts, j, 4);
                            v[0] -= borderSize;
                            v[2] -= borderSize;
                        }
                    }

                    cont->reg = reg;
                    cont->area = area;
                }
            }
        }
    }

    return mergeHoles(ctx, chf, cset);
}
} // namespace
} // namespace btsGroundBuildContoursInternal

bool btsGroundBuildBuildContours(btsGroundBuildContext* ctx,
                                 const btsGroundBuildCompactHeightfield& chf,
                                 float maxError,
                                 int maxEdgeLen,
                                 btsGroundBuildContourSet& cset,
                                 int buildFlags) {
    if (ctx == nullptr || cset.conts != nullptr || cset.nconts != 0)
        return false;
    // Commit only a complete result. The candidate destructor rolls back any failed stage.
    btsGroundBuildContourSet candidate;
    if (!btsGroundBuildContoursInternal::buildContours(
            ctx, chf, maxError, maxEdgeLen, candidate, buildFlags))
        return false;
    cset.conts = candidate.conts;
    cset.nconts = candidate.nconts;
    btsGroundBuildVcopy(cset.bmin, candidate.bmin);
    btsGroundBuildVcopy(cset.bmax, candidate.bmax);
    cset.cs = candidate.cs;
    cset.ch = candidate.ch;
    cset.width = candidate.width;
    cset.height = candidate.height;
    cset.borderSize = candidate.borderSize;
    cset.maxError = candidate.maxError;
    candidate.conts = nullptr;
    candidate.nconts = 0;
    return true;
}
