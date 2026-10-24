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
#include <cstddef>
#include <cstring>

#include "ground_builder.h"
#include "ground_builder_allocation.h"
#include "ground_builder_assertions.h"
#include "ground_builder_compact_capacity.h"

rgnGroundBuildCompactStatus
rgnGroundBuildBuildCompactHeightfield(rgnGroundBuildContext* context,
                                      const int walkableHeight,
                                      const int walkableClimb,
                                      const rgnGroundBuildHeightfield& heightfield,
                                      rgnGroundBuildCompactHeightfield& compactHeightfield) {
    rgnGroundBuildAssert(context);

    rgnGroundBuildScopedTimer timer(context, RGN_GROUND_BUILD_TIMER_BUILD_COMPACTHEIGHTFIELD);

    const int xSize = heightfield.width;
    const int zSize = heightfield.height;
    const auto prepared = rgnGroundBuildCompactInternal::prepareSpanCount(heightfield);
    if (!prepared || walkableHeight < 0 || walkableClimb < 0)
        return rgnGroundBuildCompactStatus::invalidInput;
    const int spanCount = *prepared;
    const auto cellCount = static_cast<std::size_t>(xSize) * static_cast<std::size_t>(zSize);
    const auto allocationSpanCount = static_cast<std::size_t>(spanCount);

    // Fill in header.
    compactHeightfield.width = xSize;
    compactHeightfield.height = zSize;
    compactHeightfield.spanCount = spanCount;
    compactHeightfield.walkableHeight = walkableHeight;
    compactHeightfield.walkableClimb = walkableClimb;
    compactHeightfield.maxRegions = 0;
    rgnGroundBuildVcopy(compactHeightfield.bmin, heightfield.bmin);
    rgnGroundBuildVcopy(compactHeightfield.bmax, heightfield.bmax);
    compactHeightfield.bmax[1] += static_cast<float>(walkableHeight) * heightfield.ch;
    compactHeightfield.cs = heightfield.cs;
    compactHeightfield.ch = heightfield.ch;
    compactHeightfield.cells = static_cast<rgnGroundBuildCompactCell*>(rgnGroundBuildAlloc(
        sizeof(rgnGroundBuildCompactCell) * cellCount, RGN_GROUND_BUILD_ALLOC_PERM));
    if (!compactHeightfield.cells) {
        context->log(RGN_GROUND_BUILD_LOG_ERROR,
                     "rgnGroundBuildBuildCompactHeightfield: Out of memory 'chf.cells' (%d)",
                     xSize * zSize);
        return rgnGroundBuildCompactStatus::allocationFailure;
    }
    memset(compactHeightfield.cells, 0, sizeof(rgnGroundBuildCompactCell) * cellCount);
    compactHeightfield.spans = static_cast<rgnGroundBuildCompactSpan*>(rgnGroundBuildAlloc(
        sizeof(rgnGroundBuildCompactSpan) * allocationSpanCount, RGN_GROUND_BUILD_ALLOC_PERM));
    if (!compactHeightfield.spans) {
        context->log(RGN_GROUND_BUILD_LOG_ERROR,
                     "rgnGroundBuildBuildCompactHeightfield: Out of memory 'chf.spans' (%d)",
                     spanCount);
        return rgnGroundBuildCompactStatus::allocationFailure;
    }
    memset(compactHeightfield.spans, 0, sizeof(rgnGroundBuildCompactSpan) * allocationSpanCount);
    compactHeightfield.areas = static_cast<unsigned char*>(rgnGroundBuildAlloc(
        sizeof(unsigned char) * allocationSpanCount, RGN_GROUND_BUILD_ALLOC_PERM));
    if (!compactHeightfield.areas) {
        context->log(RGN_GROUND_BUILD_LOG_ERROR,
                     "rgnGroundBuildBuildCompactHeightfield: Out of memory 'chf.areas' (%d)",
                     spanCount);
        return rgnGroundBuildCompactStatus::allocationFailure;
    }
    memset(compactHeightfield.areas,
           RGN_GROUND_BUILD_NULL_AREA,
           sizeof(unsigned char) * allocationSpanCount);

    const int MAX_HEIGHT = 0xffff;

    // Fill in cells and spans.
    int currentCellIndex = 0;
    const int numColumns = xSize * zSize;
    for (int columnIndex = 0; columnIndex < numColumns; ++columnIndex) {
        const rgnGroundBuildSpan* span = heightfield.spans[columnIndex];

        // If there are no spans at this cell, just leave the data to index=0, count=0.
        if (span == nullptr) {
            continue;
        }

        rgnGroundBuildCompactCell& cell = compactHeightfield.cells[columnIndex];
        const int firstSpanIndex = currentCellIndex;
        cell.count = 0;

        for (; span != nullptr; span = span->next) {
            if (span->area != RGN_GROUND_BUILD_NULL_AREA) {
                const int bot = static_cast<int>(span->smax);
                const int top = span->next ? static_cast<int>(span->next->smin) : MAX_HEIGHT;
                compactHeightfield.spans[currentCellIndex].y =
                    static_cast<unsigned short>(rgnGroundBuildClamp(bot, 0, 0xffff));
                compactHeightfield.spans[currentCellIndex].h =
                    static_cast<unsigned char>(rgnGroundBuildClamp(top - bot, 0, 0xff));
                compactHeightfield.areas[currentCellIndex] = span->area;
                currentCellIndex++;
                cell.count++;
            }
        }
        if (cell.count != 0) {
            // Preflight proved this occupied-column prefix fits. The redundant
            // mask expresses that proof to conversion diagnostics; it never
            // admits a truncated active index. Void-only columns remain zero,
            // so an irrelevant prefix cannot invent a representation refusal.
            cell.index = static_cast<unsigned int>(firstSpanIndex)
                         & rgnGroundBuildCompactInternal::maximumCellIndex;
        }
    }

    // Find neighbour connections.
    const int MAX_LAYERS = RGN_GROUND_BUILD_NOT_CONNECTED - 1;
    int maxLayerIndex = 0;
    const int zStride = xSize; // for readability
    for (int z = 0; z < zSize; ++z) {
        for (int x = 0; x < xSize; ++x) {
            const rgnGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
            for (int i = static_cast<int>(cell.index), ni = (cell.index + cell.count); i < ni;
                 ++i) {
                rgnGroundBuildCompactSpan& span = compactHeightfield.spans[i];

                for (int dir = 0; dir < 4; ++dir) {
                    rgnGroundBuildSetCon(span, dir, RGN_GROUND_BUILD_NOT_CONNECTED);
                    const int neighborX = x + rgnGroundBuildGetDirOffsetX(dir);
                    const int neighborZ = z + rgnGroundBuildGetDirOffsetZ(dir);
                    // First check that the neighbour cell is in bounds.
                    if (neighborX < 0 || neighborZ < 0 || neighborX >= xSize
                        || neighborZ >= zSize) {
                        continue;
                    }

                    // Iterate over all neighbour spans and check if any of the is
                    // accessible from current cell.
                    const rgnGroundBuildCompactCell& neighborCell =
                        compactHeightfield.cells[neighborX + neighborZ * zStride];
                    for (int k = static_cast<int>(neighborCell.index),
                             nk = (neighborCell.index + neighborCell.count);
                         k < nk;
                         ++k) {
                        const rgnGroundBuildCompactSpan& neighborSpan = compactHeightfield.spans[k];
                        const int bot = rgnGroundBuildMax(span.y, neighborSpan.y);
                        const int top =
                            rgnGroundBuildMin(span.y + span.h, neighborSpan.y + neighborSpan.h);

                        // Check that the gap between the spans is walkable,
                        // and that the climb height between the gaps is not too high.
                        if ((top - bot) >= walkableHeight
                            && rgnGroundBuildAbs(static_cast<int>(neighborSpan.y)
                                                 - static_cast<int>(span.y))
                                   <= walkableClimb) {
                            // Mark direction as walkable.
                            const int layerIndex = k - static_cast<int>(neighborCell.index);
                            if (layerIndex < 0 || layerIndex > MAX_LAYERS) {
                                maxLayerIndex = rgnGroundBuildMax(maxLayerIndex, layerIndex);
                                continue;
                            }
                            rgnGroundBuildSetCon(span, dir, layerIndex);
                            break;
                        }
                    }
                }
            }
        }
    }

    if (maxLayerIndex > MAX_LAYERS) {
        context->log(
            RGN_GROUND_BUILD_LOG_ERROR,
            "rgnGroundBuildBuildCompactHeightfield: Heightfield has too many layers %d (max: %d)",
            maxLayerIndex,
            MAX_LAYERS);
        // A needed adjacent span has no encodable connection. Never publish the
        // partially connected graph as complete. Isolated tall columns remain
        // supported: only an actually selected out-of-range link triggers this.
        return rgnGroundBuildCompactStatus::invalidInput;
    }

    return rgnGroundBuildCompactStatus::success;
}
