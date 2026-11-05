// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>

namespace rgn {
std::optional<Vec3> GroundFrame::toLocal(Vec3 world) const noexcept {
    const auto d = world - origin;
    if (!origin.finite() || !d.finite())
        return std::nullopt;
    switch (up) {
        case GroundUpAxis::positiveX:
            return Vec3{-d.y, d.x, d.z};
        case GroundUpAxis::positiveY:
            return d;
        case GroundUpAxis::positiveZ:
            return Vec3{d.x, d.z, -d.y};
        case GroundUpAxis::negativeX:
            return Vec3{d.y, -d.x, d.z};
        case GroundUpAxis::negativeY:
            return Vec3{-d.x, -d.y, d.z};
        case GroundUpAxis::negativeZ:
            return Vec3{d.x, -d.z, d.y};
    }
    return std::nullopt;
}
std::optional<Vec3> GroundFrame::toWorld(Vec3 local) const noexcept {
    if (!origin.finite() || !local.finite())
        return std::nullopt;
    Vec3 d;
    switch (up) {
        case GroundUpAxis::positiveX:
            d = {local.y, -local.x, local.z};
            break;
        case GroundUpAxis::positiveY:
            d = local;
            break;
        case GroundUpAxis::positiveZ:
            d = {local.x, -local.z, local.y};
            break;
        case GroundUpAxis::negativeX:
            d = {-local.y, local.x, local.z};
            break;
        case GroundUpAxis::negativeY:
            d = {-local.x, -local.y, local.z};
            break;
        case GroundUpAxis::negativeZ:
            d = {local.x, local.z, -local.y};
            break;
        default:
            return std::nullopt;
    }
    const auto world = origin + d;
    return world.finite() ? std::optional<Vec3>{world} : std::nullopt;
}
GroundSettings::GroundSettings(double cs,
                               double ch,
                               double height,
                               double radius,
                               double climb,
                               float slope,
                               float error,
                               int edge,
                               int minimumArea,
                               int mergeArea,
                               int vertices,
                               double inputError) noexcept
    : cellSize(cs), cellHeight(ch), bodyHeight(height), bodyRadius(radius), maximumClimb(climb),
      maximumSlopeDegrees(slope), maximumContourErrorCells(error), maximumEdgeLengthCells(edge),
      minimumRegionAreaCells(minimumArea), mergeRegionAreaCells(mergeArea),
      maximumVerticesPerPolygon(vertices), maximumInputError(inputError) {}
} // namespace rgn
