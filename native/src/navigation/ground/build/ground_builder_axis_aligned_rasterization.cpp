#include <rgn/navigation/ground/build/ground_builder.h>
#include <rgn/navigation/ground/build/ground_builder_rasterization_contract.h>
#include <rgn/navigation/ground/build/ground_builder_axis_aligned_rasterization.h>


namespace {

[[nodiscard]] bool sameVertex(const float* first, const float* second) noexcept {
    return first[0] == second[0] && first[1] == second[1] && first[2] == second[2];
}

[[nodiscard]] rgnGroundBuildAxisAlignedQuadResult
rasterizeBounds(const float* minimum,
                const float* maximum,
                unsigned char area,
                rgnGroundBuildHeightfield& heightfield,
                float inverseCellSize,
                float inverseCellHeight,
                int mergeThreshold) {
    if (!rgnGroundBuildRasterizationDetail::overlapBounds(minimum, maximum, heightfield.bmin, heightfield.bmax))
        return rgnGroundBuildAxisAlignedQuadResult::success;
    const float heightRange = heightfield.bmax[1] - heightfield.bmin[1];
    float spanMinimum = minimum[1] - heightfield.bmin[1];
    float spanMaximum = maximum[1] - heightfield.bmin[1];
    if (spanMaximum < 0.0F || spanMinimum > heightRange)
        return rgnGroundBuildAxisAlignedQuadResult::success;
    spanMinimum = rgnGroundBuildMax(0.0F, spanMinimum);
    spanMaximum = rgnGroundBuildMin(heightRange, spanMaximum);
    const auto encoded = rgnGroundBuildRasterizationDetail::prepareSpan(
        spanMinimum, spanMaximum, inverseCellHeight);
    if (!encoded)
        return rgnGroundBuildAxisAlignedQuadResult::invalidInput;

    int minimumX = static_cast<int>((minimum[0] - heightfield.bmin[0]) * inverseCellSize);
    int maximumX = static_cast<int>((maximum[0] - heightfield.bmin[0]) * inverseCellSize);
    int minimumZ = static_cast<int>((minimum[2] - heightfield.bmin[2]) * inverseCellSize);
    int maximumZ = static_cast<int>((maximum[2] - heightfield.bmin[2]) * inverseCellSize);
    minimumX = rgnGroundBuildClamp(minimumX, 0, heightfield.width - 1);
    maximumX = rgnGroundBuildClamp(maximumX, 0, heightfield.width - 1);
    minimumZ = rgnGroundBuildClamp(minimumZ, 0, heightfield.height - 1);
    maximumZ = rgnGroundBuildClamp(maximumZ, 0, heightfield.height - 1);
    return rgnGroundBuildAddSpanRectangleUnchecked(heightfield,
                                                   minimumX,
                                                   maximumX,
                                                   minimumZ,
                                                   maximumZ,
                                                   encoded->minimum,
                                                   encoded->maximum,
                                                   area,
                                                   mergeThreshold)
               ? rgnGroundBuildAxisAlignedQuadResult::success
               : rgnGroundBuildAxisAlignedQuadResult::failure;
}

} // namespace

rgnGroundBuildAxisAlignedQuadResult
rgnGroundBuildRasterizeAxisAlignedQuad(const float* const* vertices,
                                       unsigned char area,
                                       rgnGroundBuildHeightfield& heightfield,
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
                return rgnGroundBuildAxisAlignedQuadResult::notMatched;
            unique[uniqueCount++] = vertices[index];
        }
    }
    if (uniqueCount != 4)
        return rgnGroundBuildAxisAlignedQuadResult::notMatched;

    int constantAxis{-1};
    for (int axis = 0; axis < 3; ++axis) {
        bool constant = true;
        for (int index = 1; index < 4; ++index)
            constant = constant && unique[index][axis] == unique[0][axis];
        if (constant) {
            if (constantAxis != -1)
                return rgnGroundBuildAxisAlignedQuadResult::notMatched;
            constantAxis = axis;
        }
    }
    if (constantAxis == -1)
        return rgnGroundBuildAxisAlignedQuadResult::notMatched;

    const int firstAxis = constantAxis == 0 ? 1 : 0;
    const int secondAxis = constantAxis == 2 ? 1 : 2;
    float minimum[3];
    float maximum[3];
    rgnGroundBuildVcopy(minimum, unique[0]);
    rgnGroundBuildVcopy(maximum, unique[0]);
    for (int index = 1; index < 4; ++index) {
        rgnGroundBuildVmin(minimum, unique[index]);
        rgnGroundBuildVmax(maximum, unique[index]);
    }
    if (minimum[firstAxis] == maximum[firstAxis]
        || minimum[secondAxis] == maximum[secondAxis])
        return rgnGroundBuildAxisAlignedQuadResult::notMatched;

    unsigned int cornerMask{};
    for (const float* vertex : unique) {
        if ((vertex[firstAxis] != minimum[firstAxis]
             && vertex[firstAxis] != maximum[firstAxis])
            || (vertex[secondAxis] != minimum[secondAxis]
                && vertex[secondAxis] != maximum[secondAxis]))
            return rgnGroundBuildAxisAlignedQuadResult::notMatched;
        const unsigned int firstBit =
            vertex[firstAxis] == maximum[firstAxis] ? 1U : 0U;
        const unsigned int secondBit =
            vertex[secondAxis] == maximum[secondAxis] ? 2U : 0U;
        cornerMask |= 1U << (firstBit | secondBit);
    }
    if (cornerMask != 0x0fU)
        return rgnGroundBuildAxisAlignedQuadResult::notMatched;

    return rasterizeBounds(minimum,
                           maximum,
                           area,
                           heightfield,
                           inverseCellSize,
                           inverseCellHeight,
                           mergeThreshold);
}

rgnGroundBuildAxisAlignedBoxResult
rgnGroundBuildRasterizeAxisAlignedBox(const float* vertices,
                                      const int* triangleIndices,
                                      const unsigned char* triangleAreas,
                                      rgnGroundBuildHeightfield& heightfield,
                                      float inverseCellSize,
                                      float inverseCellHeight,
                                      int mergeThreshold) {
    const float* unique[8];
    int uniqueCount{};
    for (int index = 0; index < 36; ++index) {
        const float* vertex = rgnGroundBuildTupleAt(vertices, triangleIndices[index], 3);
        bool known{};
        for (int candidate = 0; candidate < uniqueCount; ++candidate) {
            if (sameVertex(vertex, unique[candidate])) {
                known = true;
                break;
            }
        }
        if (!known) {
            if (uniqueCount == 8)
                return rgnGroundBuildAxisAlignedBoxResult::notMatched;
            unique[uniqueCount++] = vertex;
        }
    }
    if (uniqueCount != 8)
        return rgnGroundBuildAxisAlignedBoxResult::notMatched;

    float minimum[3];
    float maximum[3];
    rgnGroundBuildVcopy(minimum, unique[0]);
    rgnGroundBuildVcopy(maximum, unique[0]);
    for (int index = 1; index < 8; ++index) {
        rgnGroundBuildVmin(minimum, unique[index]);
        rgnGroundBuildVmax(maximum, unique[index]);
    }
    if (minimum[0] == maximum[0] || minimum[1] == maximum[1]
        || minimum[2] == maximum[2])
        return rgnGroundBuildAxisAlignedBoxResult::notMatched;
    for (const float* vertex : unique) {
        for (int axis = 0; axis < 3; ++axis) {
            if (vertex[axis] != minimum[axis]
                && vertex[axis] != maximum[axis])
                return rgnGroundBuildAxisAlignedBoxResult::notMatched;
        }
    }

    unsigned char faceTriangleCounts[6]{};
    unsigned char faceCornerMasks[6]{};
    unsigned char faceAreas[6]{};
    for (int triangle = 0; triangle < 12; ++triangle) {
        const int* vertexIndices = rgnGroundBuildTupleAt(triangleIndices, triangle, 3);
        const float* triangleVertices[3]{
            rgnGroundBuildTupleAt(vertices, vertexIndices[0], 3),
            rgnGroundBuildTupleAt(vertices, vertexIndices[1], 3),
            rgnGroundBuildTupleAt(vertices, vertexIndices[2], 3),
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
            return rgnGroundBuildAxisAlignedBoxResult::notMatched;
        if (faceTriangleCounts[face] != 0 && faceAreas[face] != triangleAreas[triangle])
            return rgnGroundBuildAxisAlignedBoxResult::notMatched;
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
            return rgnGroundBuildAxisAlignedBoxResult::notMatched;
        if (face != 3 && faceAreas[face] != RGN_GROUND_BUILD_NULL_AREA)
            return rgnGroundBuildAxisAlignedBoxResult::notMatched;
    }

    const rgnGroundBuildAxisAlignedQuadResult result = rasterizeBounds(minimum,
                                                                       maximum,
                                                                       faceAreas[3],
                                                                       heightfield,
                                                                       inverseCellSize,
                                                                       inverseCellHeight,
                                                                       mergeThreshold);
    if (result == rgnGroundBuildAxisAlignedQuadResult::invalidInput)
        return rgnGroundBuildAxisAlignedBoxResult::invalidInput;
    if (result == rgnGroundBuildAxisAlignedQuadResult::failure)
        return rgnGroundBuildAxisAlignedBoxResult::failure;
    return rgnGroundBuildAxisAlignedBoxResult::success;
}

rgnGroundBuildRasterizationProgress rgnGroundBuildRasterizeAxisAlignedGeometry(rgnGroundBuildContext& context,
                                               const float* vertices,
                                               const int* triangleIndices,
                                               const unsigned char* triangleAreas,
                                               int remainingTriangles,
                                               rgnGroundBuildHeightfield& heightfield,
                                               float inverseCellSize,
                                               float inverseCellHeight,
                                               int mergeThreshold) {
    if (remainingTriangles >= 12) {
        const rgnGroundBuildAxisAlignedBoxResult box = rgnGroundBuildRasterizeAxisAlignedBox(
            vertices,
            triangleIndices,
            triangleAreas,
            heightfield,
            inverseCellSize,
            inverseCellHeight,
            mergeThreshold);
        if (box == rgnGroundBuildAxisAlignedBoxResult::invalidInput) {
            context.log(RGN_GROUND_BUILD_LOG_ERROR,
                        "rgnGroundBuildRasterizeTriangles: Unrepresentable voxel span.");
            return {rgnGroundBuildRasterizationStatus::invalidInput, 0};
        }
        if (box == rgnGroundBuildAxisAlignedBoxResult::failure) {
            context.log(RGN_GROUND_BUILD_LOG_ERROR,
                        "rgnGroundBuildRasterizeTriangles: Out of memory.");
            return {rgnGroundBuildRasterizationStatus::allocationFailure, 0};
        }
        if (box == rgnGroundBuildAxisAlignedBoxResult::success)
            return {rgnGroundBuildRasterizationStatus::success, 12};
    }
    if (remainingTriangles < 2 || triangleAreas[0] != triangleAreas[1])
        return {};
    const float* quadVertices[6]{
        rgnGroundBuildTupleAt(vertices, triangleIndices[0], 3),
        rgnGroundBuildTupleAt(vertices, triangleIndices[1], 3),
        rgnGroundBuildTupleAt(vertices, triangleIndices[2], 3),
        rgnGroundBuildTupleAt(vertices, triangleIndices[3], 3),
        rgnGroundBuildTupleAt(vertices, triangleIndices[4], 3),
        rgnGroundBuildTupleAt(vertices, triangleIndices[5], 3),
    };
    const rgnGroundBuildAxisAlignedQuadResult quad = rgnGroundBuildRasterizeAxisAlignedQuad(
        quadVertices,
        triangleAreas[0],
        heightfield,
        inverseCellSize,
        inverseCellHeight,
        mergeThreshold);
    if (quad == rgnGroundBuildAxisAlignedQuadResult::invalidInput) {
        context.log(RGN_GROUND_BUILD_LOG_ERROR,
                    "rgnGroundBuildRasterizeTriangles: Unrepresentable voxel span.");
        return {rgnGroundBuildRasterizationStatus::invalidInput, 0};
    }
    if (quad == rgnGroundBuildAxisAlignedQuadResult::failure) {
        context.log(RGN_GROUND_BUILD_LOG_ERROR,
                    "rgnGroundBuildRasterizeTriangles: Out of memory.");
        return {rgnGroundBuildRasterizationStatus::allocationFailure, 0};
    }
    return {rgnGroundBuildRasterizationStatus::success,
            quad == rgnGroundBuildAxisAlignedQuadResult::success ? 2 : 0};
}
