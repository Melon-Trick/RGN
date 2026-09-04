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

#include "ground_builder_contours_internal.h"
#include "ground_builder_mesh_internal.h"
namespace btsGroundBuildContoursInternal {
using btsGroundBuildMeshInternal::bufferBytes;
namespace {
int getCornerHeight(int x,
                    int y,
                    int i,
                    int dir,
                    const btsGroundBuildCompactHeightfield& chf,
                    bool& isBorderVertex) {
    const btsGroundBuildCompactSpan& s = chf.spans[i];
    int ch = static_cast<int>(s.y);
    int dirp = (dir + 1) & 0x3;

    unsigned int regs[4] = {0, 0, 0, 0};

    // Combine region and area codes in order to prevent
    // border vertices which are in between two areas to be removed.
    regs[0] = chf.spans[i].reg | (chf.areas[i] << 16);

    if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED) {
        const int ax = x + btsGroundBuildGetDirOffsetX(dir);
        const int ay = y + btsGroundBuildGetDirOffsetZ(dir);
        const int ai =
            static_cast<int>(chf.cells[ax + ay * chf.width].index) + btsGroundBuildGetCon(s, dir);
        const btsGroundBuildCompactSpan& as = chf.spans[ai];
        ch = btsGroundBuildMax(ch, static_cast<int>(as.y));
        regs[1] = chf.spans[ai].reg | (chf.areas[ai] << 16);
        if (btsGroundBuildGetCon(as, dirp) != BTS_GROUND_BUILD_NOT_CONNECTED) {
            const int ax2 = ax + btsGroundBuildGetDirOffsetX(dirp);
            const int ay2 = ay + btsGroundBuildGetDirOffsetZ(dirp);
            const int ai2 = static_cast<int>(chf.cells[ax2 + ay2 * chf.width].index)
                            + btsGroundBuildGetCon(as, dirp);
            const btsGroundBuildCompactSpan& as2 = chf.spans[ai2];
            ch = btsGroundBuildMax(ch, static_cast<int>(as2.y));
            regs[2] = chf.spans[ai2].reg | (chf.areas[ai2] << 16);
        }
    }
    if (btsGroundBuildGetCon(s, dirp) != BTS_GROUND_BUILD_NOT_CONNECTED) {
        const int ax = x + btsGroundBuildGetDirOffsetX(dirp);
        const int ay = y + btsGroundBuildGetDirOffsetZ(dirp);
        const int ai =
            static_cast<int>(chf.cells[ax + ay * chf.width].index) + btsGroundBuildGetCon(s, dirp);
        const btsGroundBuildCompactSpan& as = chf.spans[ai];
        ch = btsGroundBuildMax(ch, static_cast<int>(as.y));
        regs[3] = chf.spans[ai].reg | (chf.areas[ai] << 16);
        if (btsGroundBuildGetCon(as, dir) != BTS_GROUND_BUILD_NOT_CONNECTED) {
            const int ax2 = ax + btsGroundBuildGetDirOffsetX(dir);
            const int ay2 = ay + btsGroundBuildGetDirOffsetZ(dir);
            const int ai2 = static_cast<int>(chf.cells[ax2 + ay2 * chf.width].index)
                            + btsGroundBuildGetCon(as, dir);
            const btsGroundBuildCompactSpan& as2 = chf.spans[ai2];
            ch = btsGroundBuildMax(ch, static_cast<int>(as2.y));
            regs[2] = chf.spans[ai2].reg | (chf.areas[ai2] << 16);
        }
    }

    // Check if the vertex is special edge vertex, these vertices will be removed later.
    for (int j = 0; j < 4; ++j) {
        const int a = j;
        const int b = (j + 1) & 0x3;
        const int c = (j + 2) & 0x3;
        const int d = (j + 3) & 0x3;

        // The vertex is a border vertex there are two same exterior cells in a row,
        // followed by two interior cells and none of the regions are out of bounds.
        const bool twoSameExts =
            (regs[a] & regs[b] & BTS_GROUND_BUILD_BORDER_REG) != 0 && regs[a] == regs[b];
        const bool twoInts = ((regs[c] | regs[d]) & BTS_GROUND_BUILD_BORDER_REG) == 0;
        const bool intsSameArea = (regs[c] >> 16) == (regs[d] >> 16);
        const bool noZeros = regs[a] != 0 && regs[b] != 0 && regs[c] != 0 && regs[d] != 0;
        if (twoSameExts && twoInts && intsSameArea && noZeros) {
            isBorderVertex = true;
            break;
        }
    }

    return ch;
}

} // namespace

bool walkContour(int x,
                 int y,
                 int i,
                 const btsGroundBuildCompactHeightfield& chf,
                 unsigned char* flags,
                 btsGroundBuildTempVector<int>& points) {
    // Choose the first non-connected edge
    int dir = 0;
    while ((flags[i] & (1 << dir)) == 0)
        dir++;

    const int startDir = dir;
    int starti = i;

    const unsigned char area = chf.areas[i];

    // There are four directed boundary states per compact span.
    const std::size_t maximumSteps = bufferBytes<unsigned char>(chf.spanCount, 4);
    for (std::size_t step = 0; step < maximumSteps; ++step) {
        if (flags[i] & (1 << dir)) {
            // Choose the edge corner
            bool isBorderVertex = false;
            bool isAreaBorder = false;
            int px = x;
            int py = getCornerHeight(x, y, i, dir, chf, isBorderVertex);
            int pz = y;
            switch (dir) {
                case 0:
                    pz++;
                    break;
                case 1:
                    px++;
                    pz++;
                    break;
                case 2:
                    px++;
                    break;
                default:
                    break;
            }
            int r = 0;
            const btsGroundBuildCompactSpan& s = chf.spans[i];
            if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED) {
                const int ax = x + btsGroundBuildGetDirOffsetX(dir);
                const int ay = y + btsGroundBuildGetDirOffsetZ(dir);
                const int ai = static_cast<int>(chf.cells[ax + ay * chf.width].index)
                               + btsGroundBuildGetCon(s, dir);
                r = static_cast<int>(chf.spans[ai].reg);
                if (area != chf.areas[ai])
                    isAreaBorder = true;
            }
            if (isBorderVertex)
                r |= BTS_GROUND_BUILD_BORDER_VERTEX;
            if (isAreaBorder)
                r |= BTS_GROUND_BUILD_AREA_BORDER;
            // Check growth before appending the complete four-component vertex.
            if (points.size() > std::numeric_limits<int>::max() - 4)
                return false;
            if (points.capacity() - points.size() < 4) {
                const auto capacity = points.capacity();
                const auto nextCapacity =
                    capacity > 0 && capacity <= std::numeric_limits<int>::max() / 2
                        ? capacity * 2
                        : points.size() + 4;
                if (!points.reserve(nextCapacity))
                    return false;
            }
            points.push_back(px);
            points.push_back(py);
            points.push_back(pz);
            points.push_back(r);

            flags[i] = static_cast<unsigned char>(flags[i] & ~(1 << dir)); // Remove visited edges
            dir = (dir + 1) & 0x3;                                         // Rotate CW
        } else {
            int ni = -1;
            const int nx = x + btsGroundBuildGetDirOffsetX(dir);
            const int ny = y + btsGroundBuildGetDirOffsetZ(dir);
            const btsGroundBuildCompactSpan& s = chf.spans[i];
            if (btsGroundBuildGetCon(s, dir) != BTS_GROUND_BUILD_NOT_CONNECTED) {
                const btsGroundBuildCompactCell& nc = chf.cells[nx + ny * chf.width];
                ni = static_cast<int>(nc.index) + btsGroundBuildGetCon(s, dir);
            }
            if (ni == -1) {
                // Broken adjacency must not publish an open contour.
                return false;
            }
            x = nx;
            y = ny;
            i = ni;
            dir = (dir + 3) & 0x3; // Rotate CCW
        }

        if (starti == i && startDir == dir)
            return true;
    }
    return false;
}

} // namespace btsGroundBuildContoursInternal
