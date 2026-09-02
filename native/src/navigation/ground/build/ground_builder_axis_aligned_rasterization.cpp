#include <beyond_the_stars/navigation/ground/build/ground_builder.h>
#include <beyond_the_stars/navigation/ground/build/ground_builder_axis_aligned_rasterization.h>

#include <cmath>

namespace {

[[nodiscard]] bool overlapBounds(const float* firstMinimum,
                                 const float* firstMaximum,
                                 const float* secondMinimum,
                                 const float* secondMaximum) noexcept {
    return firstMinimum[0] <= secondMaximum[0] && firstMaximum[0] >= secondMinimum[0]
           && firstMinimum[1] <= secondMaximum[1] && firstMaximum[1] >= secondMinimum[1]
           && firstMinimum[2] <= secondMaximum[2] && firstMaximum[2] >= secondMinimum[2];
}

[[nodiscard]] bool sameVertex(const float* first, const float* second) noexcept {
    return first[0] == second[0] && first[1] == second[1] && first[2] == second[2];
}

} // namespace

btsGroundBuildAxisAlignedQuadResult
btsGroundBuildRasterizeAxisAlignedQuad(const float* const* vertices,
                                       unsigned char area,
                                       btsGroundBuildHeightfield& heightfield,
                                       float inverseCellSize,
                                       float inverseCellHeight,
                                       int mergeThreshold) {
    const float* unique[4];
    int uniqueCount{};
    for (int index = 0; index < 6; ++index) {
        bool known{};
        for (int candidate = 0; candidate < uniqueCount; ++candidate) {
            if (sameVertex(vertices[index], unique[candidate])) {
                known = true;
                break;
            }
        }
        if (!known) {
            if (uniqueCount == 4)
                return btsGroundBuildAxisAlignedQuadResult::notMatched;
            unique[uniqueCount++] = vertices[index];
        }
    }
    if (uniqueCount != 4)
        return btsGroundBuildAxisAlignedQuadResult::notMatched;

    int constantAxis{-1};
    for (int axis = 0; axis < 3; ++axis) {
        bool constant = true;
        for (int index = 1; index < 4; ++index)
            constant = constant && unique[index][axis] == unique[0][axis];
        if (constant) {
            if (constantAxis != -1)
                return btsGroundBuildAxisAlignedQuadResult::notMatched;
            constantAxis = axis;
        }
    }
    if (constantAxis == -1)
        return btsGroundBuildAxisAlignedQuadResult::notMatched;

    const int firstAxis = constantAxis == 0 ? 1 : 0;
    const int secondAxis = constantAxis == 2 ? 1 : 2;
    float minimum[3];
    float maximum[3];
    btsGroundBuildVcopy(minimum, unique[0]);
    btsGroundBuildVcopy(maximum, unique[0]);
    for (int index = 1; index < 4; ++index) {
        btsGroundBuildVmin(minimum, unique[index]);
        btsGroundBuildVmax(maximum, unique[index]);
    }
    if (minimum[firstAxis] == maximum[firstAxis]
        || minimum[secondAxis] == maximum[secondAxis])
        return btsGroundBuildAxisAlignedQuadResult::notMatched;

    unsigned int cornerMask{};
    for (int index = 0; index < 4; ++index) {
        if ((unique[index][firstAxis] != minimum[firstAxis]
             && unique[index][firstAxis] != maximum[firstAxis])
            || (unique[index][secondAxis] != minimum[secondAxis]
                && unique[index][secondAxis] != maximum[secondAxis]))
            return btsGroundBuildAxisAlignedQuadResult::notMatched;
        const unsigned int firstBit =
            unique[index][firstAxis] == maximum[firstAxis] ? 1U : 0U;
        const unsigned int secondBit =
            unique[index][secondAxis] == maximum[secondAxis] ? 2U : 0U;
        cornerMask |= 1U << (firstBit | secondBit);
    }
    if (cornerMask != 0x0fU)
        return btsGroundBuildAxisAlignedQuadResult::notMatched;

    if (!overlapBounds(minimum, maximum, heightfield.bmin, heightfield.bmax))
        return btsGroundBuildAxisAlignedQuadResult::success;
    const float heightRange = heightfield.bmax[1] - heightfield.bmin[1];
    float spanMinimum = minimum[1] - heightfield.bmin[1];
    float spanMaximum = maximum[1] - heightfield.bmin[1];
    if (spanMaximum < 0.0F || spanMinimum > heightRange)
        return btsGroundBuildAxisAlignedQuadResult::success;
    spanMinimum = btsGroundBuildMax(0.0F, spanMinimum);
    spanMaximum = btsGroundBuildMin(heightRange, spanMaximum);
    const auto spanMinimumCell = static_cast<unsigned short>(btsGroundBuildClamp(
        static_cast<int>(std::floor(spanMinimum * inverseCellHeight)),
        0,
        BTS_GROUND_BUILD_SPAN_MAX_HEIGHT));
    const auto spanMaximumCell = static_cast<unsigned short>(btsGroundBuildClamp(
        static_cast<int>(std::ceil(spanMaximum * inverseCellHeight)),
        static_cast<int>(spanMinimumCell) + 1,
        BTS_GROUND_BUILD_SPAN_MAX_HEIGHT));

    int minimumX = static_cast<int>((minimum[0] - heightfield.bmin[0]) * inverseCellSize);
    int maximumX = static_cast<int>((maximum[0] - heightfield.bmin[0]) * inverseCellSize);
    int minimumZ = static_cast<int>((minimum[2] - heightfield.bmin[2]) * inverseCellSize);
    int maximumZ = static_cast<int>((maximum[2] - heightfield.bmin[2]) * inverseCellSize);
    minimumX = btsGroundBuildClamp(minimumX, 0, heightfield.width - 1);
    maximumX = btsGroundBuildClamp(maximumX, 0, heightfield.width - 1);
    minimumZ = btsGroundBuildClamp(minimumZ, 0, heightfield.height - 1);
    maximumZ = btsGroundBuildClamp(maximumZ, 0, heightfield.height - 1);
    return btsGroundBuildAddSpanRectangleUnchecked(heightfield,
                                                   minimumX,
                                                   maximumX,
                                                   minimumZ,
                                                   maximumZ,
                                                   spanMinimumCell,
                                                   spanMaximumCell,
                                                   area,
                                                   mergeThreshold)
               ? btsGroundBuildAxisAlignedQuadResult::success
               : btsGroundBuildAxisAlignedQuadResult::failure;
}
