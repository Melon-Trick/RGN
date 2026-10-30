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
#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "ground_builder.h"
#include "ground_builder_allocation.h"

namespace rgnGroundBuildErosion {
// Static storage contract: lossless unsigned distance units for the existing 2/3 chamfer
// metric, not an alternate erosion algorithm or user-selectable policy. bool is excluded.
template <class T>
concept DistanceStorage = std::unsigned_integral<T> && (std::numeric_limits<T>::digits >= 8)
                          && (std::numeric_limits<T>::digits <= 32);

template <DistanceStorage Distance>
Distance addDistance(Distance value, int cost) noexcept {
    // Each cardinal/diagonal step costs 2/3 distance units. Widen before adding so the
    // all-ones unreachable sentinel saturates rather than wrapping for every storage width.
    using Accumulator = std::conditional_t<(std::numeric_limits<Distance>::digits
                                            < std::numeric_limits<int>::digits),
                                           int,
                                           std::uint64_t>;
    return static_cast<Distance>(
        std::min(static_cast<Accumulator>(value) + static_cast<Accumulator>(cost),
                 static_cast<Accumulator>(std::numeric_limits<Distance>::max())));
}

// Borrows a valid compact field with in-range cell/span connections and nonnegative span
// count. minBoundaryDistance must fit Distance. Only the final area mask is mutated;
// allocation refusal leaves every area unchanged. No published provider is accessed here.
// For c grid cells and n compact spans: O(c+n) time, n*sizeof(Distance) auxiliary bytes,
// O(1) other space, zero retained storage. Each span has at most four neighbours. This
// preserves the two-pass 2/3 chamfer approximation, not exact Euclidean clearance.
// Callback/allocator/reclamation and caller timer costs are excluded. Choosing the smallest
// lossless representation preserves the ordinary one-byte/span cost; wider requests pay
// two/four bytes/span without a hidden radius cap, fallback, or increased public budget.
template <DistanceStorage Distance>
bool erode(rgnGroundBuildContext* context,
           Distance minBoundaryDistance,
           rgnGroundBuildCompactHeightfield& compactHeightfield) {
    const int xSize = compactHeightfield.width;
    const int zSize = compactHeightfield.height;
    const int& zStride = xSize; // For readability

    const auto count = static_cast<std::size_t>(compactHeightfield.spanCount);
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(Distance))
        return false;
    auto* distanceToBoundary = static_cast<Distance*>(
        rgnGroundBuildAlloc(sizeof(Distance) * count, RGN_GROUND_BUILD_ALLOC_TEMP));
    if (!distanceToBoundary) {
        context->log(RGN_GROUND_BUILD_LOG_ERROR,
                     "erodeWalkableArea: Out of memory 'dist' (%d).",
                     compactHeightfield.spanCount);
        return false;
    }
    std::fill_n(distanceToBoundary, count, std::numeric_limits<Distance>::max());

    // Mark boundary cells.
    for (int z = 0; z < zSize; ++z) {
        for (int x = 0; x < xSize; ++x) {
            const rgnGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
            for (int spanIndex = static_cast<int>(cell.index),
                     maxSpanIndex = (cell.index + cell.count);
                 spanIndex < maxSpanIndex;
                 ++spanIndex) {
                if (compactHeightfield.areas[spanIndex] == RGN_GROUND_BUILD_NULL_AREA) {
                    distanceToBoundary[spanIndex] = 0;
                    continue;
                }
                const rgnGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

                // Check that there is a non-null adjacent span in each of the 4 cardinal
                // directions.
                int neighborCount = 0;
                for (int direction = 0; direction < 4; ++direction) {
                    const int neighborConnection = rgnGroundBuildGetCon(span, direction);
                    if (neighborConnection == RGN_GROUND_BUILD_NOT_CONNECTED) {
                        break;
                    }

                    const int neighborX = x + rgnGroundBuildGetDirOffsetX(direction);
                    const int neighborZ = z + rgnGroundBuildGetDirOffsetZ(direction);
                    const int neighborSpanIndex =
                        static_cast<int>(
                            compactHeightfield.cells[neighborX + neighborZ * zStride].index)
                        + neighborConnection;

                    if (compactHeightfield.areas[neighborSpanIndex] == RGN_GROUND_BUILD_NULL_AREA) {
                        break;
                    }
                    neighborCount++;
                }

                // At least one missing neighbour, so this is a boundary cell.
                if (neighborCount != 4) {
                    distanceToBoundary[spanIndex] = 0;
                }
            }
        }
    }

    Distance newDistance{};

    // Pass 1
    for (int z = 0; z < zSize; ++z) {
        for (int x = 0; x < xSize; ++x) {
            const rgnGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
            const int maxSpanIndex = (cell.index + cell.count);
            for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex;
                 ++spanIndex) {
                const rgnGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

                if (rgnGroundBuildGetCon(span, 0) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                    // (-1,0)
                    const int aX = x + rgnGroundBuildGetDirOffsetX(0);
                    const int aY = z + rgnGroundBuildGetDirOffsetZ(0);
                    const int aIndex =
                        static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index)
                        + rgnGroundBuildGetCon(span, 0);
                    const rgnGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
                    newDistance = addDistance(distanceToBoundary[aIndex], 2);
                    if (newDistance < distanceToBoundary[spanIndex]) {
                        distanceToBoundary[spanIndex] = newDistance;
                    }

                    // (-1,-1)
                    if (rgnGroundBuildGetCon(aSpan, 3) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                        const int bX = aX + rgnGroundBuildGetDirOffsetX(3);
                        const int bY = aY + rgnGroundBuildGetDirOffsetZ(3);
                        const int bIndex =
                            static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index)
                            + rgnGroundBuildGetCon(aSpan, 3);
                        newDistance = addDistance(distanceToBoundary[bIndex], 3);
                        if (newDistance < distanceToBoundary[spanIndex]) {
                            distanceToBoundary[spanIndex] = newDistance;
                        }
                    }
                }
                if (rgnGroundBuildGetCon(span, 3) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                    // (0,-1)
                    const int aX = x + rgnGroundBuildGetDirOffsetX(3);
                    const int aY = z + rgnGroundBuildGetDirOffsetZ(3);
                    const int aIndex =
                        static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index)
                        + rgnGroundBuildGetCon(span, 3);
                    const rgnGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
                    newDistance = addDistance(distanceToBoundary[aIndex], 2);
                    if (newDistance < distanceToBoundary[spanIndex]) {
                        distanceToBoundary[spanIndex] = newDistance;
                    }

                    // (1,-1)
                    if (rgnGroundBuildGetCon(aSpan, 2) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                        const int bX = aX + rgnGroundBuildGetDirOffsetX(2);
                        const int bY = aY + rgnGroundBuildGetDirOffsetZ(2);
                        const int bIndex =
                            static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index)
                            + rgnGroundBuildGetCon(aSpan, 2);
                        newDistance = addDistance(distanceToBoundary[bIndex], 3);
                        if (newDistance < distanceToBoundary[spanIndex]) {
                            distanceToBoundary[spanIndex] = newDistance;
                        }
                    }
                }
            }
        }
    }

    // Pass 2
    for (int z = zSize - 1; z >= 0; --z) {
        for (int x = xSize - 1; x >= 0; --x) {
            const rgnGroundBuildCompactCell& cell = compactHeightfield.cells[x + z * zStride];
            const int maxSpanIndex = (cell.index + cell.count);
            for (int spanIndex = static_cast<int>(cell.index); spanIndex < maxSpanIndex;
                 ++spanIndex) {
                const rgnGroundBuildCompactSpan& span = compactHeightfield.spans[spanIndex];

                if (rgnGroundBuildGetCon(span, 2) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                    // (1,0)
                    const int aX = x + rgnGroundBuildGetDirOffsetX(2);
                    const int aY = z + rgnGroundBuildGetDirOffsetZ(2);
                    const int aIndex =
                        static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index)
                        + rgnGroundBuildGetCon(span, 2);
                    const rgnGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
                    newDistance = addDistance(distanceToBoundary[aIndex], 2);
                    if (newDistance < distanceToBoundary[spanIndex]) {
                        distanceToBoundary[spanIndex] = newDistance;
                    }

                    // (1,1)
                    if (rgnGroundBuildGetCon(aSpan, 1) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                        const int bX = aX + rgnGroundBuildGetDirOffsetX(1);
                        const int bY = aY + rgnGroundBuildGetDirOffsetZ(1);
                        const int bIndex =
                            static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index)
                            + rgnGroundBuildGetCon(aSpan, 1);
                        newDistance = addDistance(distanceToBoundary[bIndex], 3);
                        if (newDistance < distanceToBoundary[spanIndex]) {
                            distanceToBoundary[spanIndex] = newDistance;
                        }
                    }
                }
                if (rgnGroundBuildGetCon(span, 1) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                    // (0,1)
                    const int aX = x + rgnGroundBuildGetDirOffsetX(1);
                    const int aY = z + rgnGroundBuildGetDirOffsetZ(1);
                    const int aIndex =
                        static_cast<int>(compactHeightfield.cells[aX + aY * xSize].index)
                        + rgnGroundBuildGetCon(span, 1);
                    const rgnGroundBuildCompactSpan& aSpan = compactHeightfield.spans[aIndex];
                    newDistance = addDistance(distanceToBoundary[aIndex], 2);
                    if (newDistance < distanceToBoundary[spanIndex]) {
                        distanceToBoundary[spanIndex] = newDistance;
                    }

                    // (-1,1)
                    if (rgnGroundBuildGetCon(aSpan, 0) != RGN_GROUND_BUILD_NOT_CONNECTED) {
                        const int bX = aX + rgnGroundBuildGetDirOffsetX(0);
                        const int bY = aY + rgnGroundBuildGetDirOffsetZ(0);
                        const int bIndex =
                            static_cast<int>(compactHeightfield.cells[bX + bY * xSize].index)
                            + rgnGroundBuildGetCon(aSpan, 0);
                        newDistance = addDistance(distanceToBoundary[bIndex], 3);
                        if (newDistance < distanceToBoundary[spanIndex]) {
                            distanceToBoundary[spanIndex] = newDistance;
                        }
                    }
                }
            }
        }
    }

    for (int spanIndex = 0; spanIndex < compactHeightfield.spanCount; ++spanIndex) {
        if (distanceToBoundary[spanIndex] < minBoundaryDistance) {
            compactHeightfield.areas[spanIndex] = RGN_GROUND_BUILD_NULL_AREA;
        }
    }

    rgnGroundBuildFree(distanceToBoundary);

    return true;
}
} // namespace rgnGroundBuildErosion
