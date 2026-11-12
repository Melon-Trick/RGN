// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/ground.h>
#include <cmath>

namespace rgn {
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
bool GroundSettings::valid() const noexcept {
    return std::isfinite(cellSize) && cellSize > 0 && std::isfinite(cellHeight) && cellHeight > 0
           && std::isfinite(bodyHeight) && bodyHeight > 0 && std::isfinite(bodyRadius)
           && bodyRadius >= 0 && std::isfinite(maximumClimb) && maximumClimb >= 0
           && std::isfinite(maximumSlopeDegrees) && maximumSlopeDegrees >= 0
           && maximumSlopeDegrees < 90 && std::isfinite(maximumContourErrorCells)
           && maximumContourErrorCells >= 0 && maximumEdgeLengthCells >= 0
           && minimumRegionAreaCells >= 0 && mergeRegionAreaCells >= 0
           && maximumVerticesPerPolygon >= 3 && std::isfinite(maximumInputError)
           && maximumInputError >= 0;
}
} // namespace rgn
