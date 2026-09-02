#pragma once

struct btsGroundBuildHeightfield;
class btsGroundBuildContext;

enum class btsGroundBuildAxisAlignedQuadResult {
    notMatched,
    success,
    failure,
};

enum class btsGroundBuildAxisAlignedBoxResult {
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

[[nodiscard]] btsGroundBuildAxisAlignedBoxResult
btsGroundBuildRasterizeAxisAlignedBox(const float* vertices,
                                      const int* triangleIndices,
                                      const unsigned char* triangleAreas,
                                      btsGroundBuildHeightfield& heightfield,
                                      float inverseCellSize,
                                      float inverseCellHeight,
                                      int mergeThreshold);

[[nodiscard]] int
btsGroundBuildRasterizeAxisAlignedGeometry(btsGroundBuildContext& context,
                                           const float* vertices,
                                           const int* triangleIndices,
                                           const unsigned char* triangleAreas,
                                           int remainingTriangles,
                                           btsGroundBuildHeightfield& heightfield,
                                           float inverseCellSize,
                                           float inverseCellHeight,
                                           int mergeThreshold);
