#pragma once

#include <beyond_the_stars/navigation/streaming/navigation_chunk.h>

#include <cmath>

namespace beyond_the_stars::detail {

[[nodiscard]] inline bool
rangesOverlap(float firstMin, float firstMax, float secondMin, float secondMax) noexcept {
    return firstMax >= secondMin && secondMax >= firstMin;
}

[[nodiscard]] inline bool oppositeBoundaryFacesOverlap(const ChunkBoundaryVoxel& first,
                                                       const Aabb& firstBounds,
                                                       const ChunkBoundaryVoxel& second,
                                                       const Aabb& secondBounds,
                                                       float maximumGap) noexcept {
    const auto connected = [&](BoundaryFace firstFace,
                               BoundaryFace secondFace,
                               float gap,
                               bool firstOverlap,
                               bool secondOverlap) {
        return first.on(firstFace) && second.on(secondFace) && gap <= maximumGap && firstOverlap
               && secondOverlap;
    };
    return connected(
               BoundaryFace::maximumX,
               BoundaryFace::minimumX,
               std::abs(firstBounds.max.x - secondBounds.min.x),
               rangesOverlap(
                   firstBounds.min.y, firstBounds.max.y, secondBounds.min.y, secondBounds.max.y),
               rangesOverlap(
                   firstBounds.min.z, firstBounds.max.z, secondBounds.min.z, secondBounds.max.z))
           || connected(
               BoundaryFace::minimumX,
               BoundaryFace::maximumX,
               std::abs(firstBounds.min.x - secondBounds.max.x),
               rangesOverlap(
                   firstBounds.min.y, firstBounds.max.y, secondBounds.min.y, secondBounds.max.y),
               rangesOverlap(
                   firstBounds.min.z, firstBounds.max.z, secondBounds.min.z, secondBounds.max.z))
           || connected(
               BoundaryFace::maximumY,
               BoundaryFace::minimumY,
               std::abs(firstBounds.max.y - secondBounds.min.y),
               rangesOverlap(
                   firstBounds.min.x, firstBounds.max.x, secondBounds.min.x, secondBounds.max.x),
               rangesOverlap(
                   firstBounds.min.z, firstBounds.max.z, secondBounds.min.z, secondBounds.max.z))
           || connected(
               BoundaryFace::minimumY,
               BoundaryFace::maximumY,
               std::abs(firstBounds.min.y - secondBounds.max.y),
               rangesOverlap(
                   firstBounds.min.x, firstBounds.max.x, secondBounds.min.x, secondBounds.max.x),
               rangesOverlap(
                   firstBounds.min.z, firstBounds.max.z, secondBounds.min.z, secondBounds.max.z))
           || connected(
               BoundaryFace::maximumZ,
               BoundaryFace::minimumZ,
               std::abs(firstBounds.max.z - secondBounds.min.z),
               rangesOverlap(
                   firstBounds.min.x, firstBounds.max.x, secondBounds.min.x, secondBounds.max.x),
               rangesOverlap(
                   firstBounds.min.y, firstBounds.max.y, secondBounds.min.y, secondBounds.max.y))
           || connected(
               BoundaryFace::minimumZ,
               BoundaryFace::maximumZ,
               std::abs(firstBounds.min.z - secondBounds.max.z),
               rangesOverlap(
                   firstBounds.min.x, firstBounds.max.x, secondBounds.min.x, secondBounds.max.x),
               rangesOverlap(
                   firstBounds.min.y, firstBounds.max.y, secondBounds.min.y, secondBounds.max.y));
}

} // namespace beyond_the_stars::detail
