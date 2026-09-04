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

[[nodiscard]] btsGroundBuildAxisAlignedQuadResult
rasterizeBounds(const float* minimum,
                const float* maximum,
                unsigned char area,
                btsGroundBuildHeightfield& heightfield,
                float inverseCellSize,
                float inverseCellHeight,
                int mergeThreshold) {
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
    for (const float* vertex : unique) {
        if ((vertex[firstAxis] != minimum[firstAxis]
             && vertex[firstAxis] != maximum[firstAxis])
            || (vertex[secondAxis] != minimum[secondAxis]
                && vertex[secondAxis] != maximum[secondAxis]))
            return btsGroundBuildAxisAlignedQuadResult::notMatched;
        const unsigned int firstBit =
            vertex[firstAxis] == maximum[firstAxis] ? 1U : 0U;
        const unsigned int secondBit =
            vertex[secondAxis] == maximum[secondAxis] ? 2U : 0U;
        cornerMask |= 1U << (firstBit | secondBit);
    }
    if (cornerMask != 0x0fU)
        return btsGroundBuildAxisAlignedQuadResult::notMatched;

    return rasterizeBounds(minimum,
                           maximum,
                           area,
                           heightfield,
                           inverseCellSize,
                           inverseCellHeight,
                           mergeThreshold);
}

btsGroundBuildAxisAlignedBoxResult
btsGroundBuildRasterizeAxisAlignedBox(const float* vertices,
                                      const int* triangleIndices,
                                      const unsigned char* triangleAreas,
                                      btsGroundBuildHeightfield& heightfield,
                                      float inverseCellSize,
                                      float inverseCellHeight,
                                      int mergeThreshold) {
    const float* unique[8];
    int uniqueCount{};
    for (int index = 0; index < 36; ++index) {
        const float* vertex = btsGroundBuildTupleAt(vertices, triangleIndices[index], 3);
        bool known{};
        for (int candidate = 0; candidate < uniqueCount; ++candidate) {
            if (sameVertex(vertex, unique[candidate])) {
                known = true;
                break;
            }
        }
        if (!known) {
            if (uniqueCount == 8)
                return btsGroundBuildAxisAlignedBoxResult::notMatched;
            unique[uniqueCount++] = vertex;
        }
    }
    if (uniqueCount != 8)
        return btsGroundBuildAxisAlignedBoxResult::notMatched;

    float minimum[3];
    float maximum[3];
    btsGroundBuildVcopy(minimum, unique[0]);
    btsGroundBuildVcopy(maximum, unique[0]);
    for (int index = 1; index < 8; ++index) {
        btsGroundBuildVmin(minimum, unique[index]);
        btsGroundBuildVmax(maximum, unique[index]);
    }
    if (minimum[0] == maximum[0] || minimum[1] == maximum[1]
        || minimum[2] == maximum[2])
        return btsGroundBuildAxisAlignedBoxResult::notMatched;
    for (const float* vertex : unique) {
        for (int axis = 0; axis < 3; ++axis) {
            if (vertex[axis] != minimum[axis]
                && vertex[axis] != maximum[axis])
                return btsGroundBuildAxisAlignedBoxResult::notMatched;
        }
    }

    unsigned char faceTriangleCounts[6]{};
    unsigned char faceCornerMasks[6]{};
    unsigned char faceAreas[6]{};
    for (int triangle = 0; triangle < 12; ++triangle) {
        const int* vertexIndices = btsGroundBuildTupleAt(triangleIndices, triangle, 3);
        const float* triangleVertices[3]{
            btsGroundBuildTupleAt(vertices, vertexIndices[0], 3),
            btsGroundBuildTupleAt(vertices, vertexIndices[1], 3),
            btsGroundBuildTupleAt(vertices, vertexIndices[2], 3),
        };
        int face{-1};
        for (int axis = 0; axis < 3 && face == -1; ++axis) {
            for (int side = 0; side < 2; ++side) {
                const float coordinate = side == 0 ? minimum[axis] : maximum[axis];
                if (triangleVertices[0][axis] == coordinate
                    && triangleVertices[1][axis] == coordinate
                    && triangleVertices[2][axis] == coordinate) {
                    face = axis * 2 + side;
                    break;
                }
            }
        }
        if (face == -1 || faceTriangleCounts[face] == 2)
            return btsGroundBuildAxisAlignedBoxResult::notMatched;
        if (faceTriangleCounts[face] != 0 && faceAreas[face] != triangleAreas[triangle])
            return btsGroundBuildAxisAlignedBoxResult::notMatched;
        faceAreas[face] = triangleAreas[triangle];
        ++faceTriangleCounts[face];
        const int firstAxis = face / 2 == 0 ? 1 : 0;
        const int secondAxis = face / 2 == 2 ? 1 : 2;
        for (const float* vertex : triangleVertices) {
            const unsigned int firstBit = vertex[firstAxis] == maximum[firstAxis] ? 1U : 0U;
            const unsigned int secondBit = vertex[secondAxis] == maximum[secondAxis] ? 2U : 0U;
            faceCornerMasks[face] = static_cast<unsigned char>(
                faceCornerMasks[face] | (1U << (firstBit | secondBit)));
        }
    }
    for (int face = 0; face < 6; ++face) {
        if (faceTriangleCounts[face] != 2 || faceCornerMasks[face] != 0x0fU)
            return btsGroundBuildAxisAlignedBoxResult::notMatched;
        if (face != 3 && faceAreas[face] != BTS_GROUND_BUILD_NULL_AREA)
            return btsGroundBuildAxisAlignedBoxResult::notMatched;
    }

    const btsGroundBuildAxisAlignedQuadResult result = rasterizeBounds(minimum,
                                                                       maximum,
                                                                       faceAreas[3],
                                                                       heightfield,
                                                                       inverseCellSize,
                                                                       inverseCellHeight,
                                                                       mergeThreshold);
    if (result == btsGroundBuildAxisAlignedQuadResult::failure)
        return btsGroundBuildAxisAlignedBoxResult::failure;
    return btsGroundBuildAxisAlignedBoxResult::success;
}

int btsGroundBuildRasterizeAxisAlignedGeometry(btsGroundBuildContext& context,
                                               const float* vertices,
                                               const int* triangleIndices,
                                               const unsigned char* triangleAreas,
                                               int remainingTriangles,
                                               btsGroundBuildHeightfield& heightfield,
                                               float inverseCellSize,
                                               float inverseCellHeight,
                                               int mergeThreshold) {
    if (remainingTriangles >= 12) {
        const btsGroundBuildAxisAlignedBoxResult box = btsGroundBuildRasterizeAxisAlignedBox(
            vertices,
            triangleIndices,
            triangleAreas,
            heightfield,
            inverseCellSize,
            inverseCellHeight,
            mergeThreshold);
        if (box == btsGroundBuildAxisAlignedBoxResult::failure) {
            context.log(BTS_GROUND_BUILD_LOG_ERROR,
                        "btsGroundBuildRasterizeTriangles: Out of memory.");
            return -1;
        }
        if (box == btsGroundBuildAxisAlignedBoxResult::success)
            return 12;
    }
    if (remainingTriangles < 2 || triangleAreas[0] != triangleAreas[1])
        return 0;
    const float* quadVertices[6]{
        btsGroundBuildTupleAt(vertices, triangleIndices[0], 3),
        btsGroundBuildTupleAt(vertices, triangleIndices[1], 3),
        btsGroundBuildTupleAt(vertices, triangleIndices[2], 3),
        btsGroundBuildTupleAt(vertices, triangleIndices[3], 3),
        btsGroundBuildTupleAt(vertices, triangleIndices[4], 3),
        btsGroundBuildTupleAt(vertices, triangleIndices[5], 3),
    };
    const btsGroundBuildAxisAlignedQuadResult quad = btsGroundBuildRasterizeAxisAlignedQuad(
        quadVertices,
        triangleAreas[0],
        heightfield,
        inverseCellSize,
        inverseCellHeight,
        mergeThreshold);
    if (quad == btsGroundBuildAxisAlignedQuadResult::failure) {
        context.log(BTS_GROUND_BUILD_LOG_ERROR,
                    "btsGroundBuildRasterizeTriangles: Out of memory.");
        return -1;
    }
    return quad == btsGroundBuildAxisAlignedQuadResult::success ? 2 : 0;
}
