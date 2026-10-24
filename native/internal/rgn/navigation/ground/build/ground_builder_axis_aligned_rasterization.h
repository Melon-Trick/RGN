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

#include "ground_builder_rasterization_contract.h"

namespace rgnGroundBuildRasterizationDetail {
inline bool overlapBounds(const float* aMin, const float* aMax, const float* bMin, const float* bMax) noexcept {
    return aMin[0] <= bMax[0] && aMax[0] >= bMin[0]
        && aMin[1] <= bMax[1] && aMax[1] >= bMin[1]
        && aMin[2] <= bMax[2] && aMax[2] >= bMin[2];
}
}

struct rgnGroundBuildHeightfield;
class rgnGroundBuildContext;

enum class rgnGroundBuildAxisAlignedQuadResult {
    notMatched,
    success,
    failure,
    invalidInput,
};

enum class rgnGroundBuildAxisAlignedBoxResult {
    notMatched,
    success,
    failure,
    invalidInput,
};

[[nodiscard]] bool
rgnGroundBuildAddSpanRectangleUnchecked(rgnGroundBuildHeightfield& heightfield,
                                        int minimumX,
                                        int maximumX,
                                        int minimumZ,
                                        int maximumZ,
                                        unsigned short minimumHeight,
                                        unsigned short maximumHeight,
                                        unsigned char area,
                                        int mergeThreshold);

[[nodiscard]] rgnGroundBuildAxisAlignedQuadResult
rgnGroundBuildRasterizeAxisAlignedQuad(const float* const* vertices,
                                       unsigned char area,
                                       rgnGroundBuildHeightfield& heightfield,
                                       float inverseCellSize,
                                       float inverseCellHeight,
                                       int mergeThreshold);

[[nodiscard]] rgnGroundBuildAxisAlignedBoxResult
rgnGroundBuildRasterizeAxisAlignedBox(const float* vertices,
                                      const int* triangleIndices,
                                      const unsigned char* triangleAreas,
                                      rgnGroundBuildHeightfield& heightfield,
                                      float inverseCellSize,
                                      float inverseCellHeight,
                                      int mergeThreshold);

[[nodiscard]] rgnGroundBuildRasterizationProgress
rgnGroundBuildRasterizeAxisAlignedGeometry(rgnGroundBuildContext& context,
                                           const float* vertices,
                                           const int* triangleIndices,
                                           const unsigned char* triangleAreas,
                                           int remainingTriangles,
                                           rgnGroundBuildHeightfield& heightfield,
                                           float inverseCellSize,
                                           float inverseCellHeight,
                                           int mergeThreshold);
