#pragma once

struct btsGroundBuildHeightfield;

enum class btsGroundBuildAxisAlignedQuadResult {
    notMatched,
    success,
    failure,
};

[[nodiscard]] bool
btsGroundBuildAddSpanRectangleUnchecked(btsGroundBuildHeightfield& heightfield,
                                        int minimumX,
                                        int maximumX,
                                        int minimumZ,
                                        int maximumZ,
                                        unsigned short minimumHeight,
                                        unsigned short maximumHeight,
                                        unsigned char area,
                                        int mergeThreshold);

[[nodiscard]] btsGroundBuildAxisAlignedQuadResult
btsGroundBuildRasterizeAxisAlignedQuad(const float* const* vertices,
                                       unsigned char area,
                                       btsGroundBuildHeightfield& heightfield,
                                       float inverseCellSize,
                                       float inverseCellHeight,
                                       int mergeThreshold);
