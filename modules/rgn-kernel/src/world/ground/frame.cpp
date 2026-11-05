// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>
#include <rgn/world/cardinal_rotation.h>

namespace rgn {
namespace {
using enum CardinalAxis;
// The existing six GroundUpAxis values also fix the yaw around local +Y.
constexpr auto xUp = *CardinalRotation::fromAxes(negativeY, positiveX, positiveZ);
constexpr auto zUp = *CardinalRotation::fromAxes(positiveX, positiveZ, negativeY);
constexpr auto minusXUp = *CardinalRotation::fromAxes(positiveY, negativeX, positiveZ);
constexpr auto minusYUp = *CardinalRotation::fromAxes(negativeX, negativeY, positiveZ);
constexpr auto minusZUp = *CardinalRotation::fromAxes(positiveX, negativeZ, positiveY);

std::optional<CardinalRotation> groundRotation(GroundUpAxis up) noexcept {
    switch (up) {
        case GroundUpAxis::positiveX:
            return xUp;
        case GroundUpAxis::positiveY:
            return CardinalRotation{};
        case GroundUpAxis::positiveZ:
            return zUp;
        case GroundUpAxis::negativeX:
            return minusXUp;
        case GroundUpAxis::negativeY:
            return minusYUp;
        case GroundUpAxis::negativeZ:
            return minusZUp;
    }
    return std::nullopt;
}
} // namespace

std::optional<Vec3> GroundFrame::toLocal(Vec3 world) const noexcept {
    const auto d = world - origin;
    if (!origin.finite() || !d.finite())
        return std::nullopt;
    const auto rotation = groundRotation(up);
    return rotation ? std::optional{rotation->unrotate(d)} : std::nullopt;
}
std::optional<Vec3> GroundFrame::toWorld(Vec3 local) const noexcept {
    if (!origin.finite() || !local.finite())
        return std::nullopt;
    const auto rotation = groundRotation(up);
    if (!rotation)
        return std::nullopt;
    const auto world = origin + rotation->rotate(local);
    return world.finite() ? std::optional<Vec3>{world} : std::nullopt;
}
GroundSettings::GroundSettings(double cellSize,
                               double cellHeight,
                               double bodyHeight,
                               double bodyRadius,
                               double maximumClimb,
                               float maximumSlopeDegrees,
                               float maximumContourErrorCells,
                               int maximumEdgeLengthCells,
                               int minimumRegionAreaCells,
                               int mergeRegionAreaCells,
                               int maximumVerticesPerPolygon,
                               double maximumInputError) noexcept
    : cellSize(cellSize), cellHeight(cellHeight), bodyHeight(bodyHeight), bodyRadius(bodyRadius),
      maximumClimb(maximumClimb), maximumSlopeDegrees(maximumSlopeDegrees),
      maximumContourErrorCells(maximumContourErrorCells),
      maximumEdgeLengthCells(maximumEdgeLengthCells),
      minimumRegionAreaCells(minimumRegionAreaCells), mergeRegionAreaCells(mergeRegionAreaCells),
      maximumVerticesPerPolygon(maximumVerticesPerPolygon), maximumInputError(maximumInputError) {}
} // namespace rgn
