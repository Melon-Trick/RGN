#pragma once

#include <rgn/navigation/foundation/distance.h>
#include <rgn/world/geometry/voxel_grid_geometry.h>
#include <rgn/world/spatial/voxel_page_layout.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstdint>

namespace rgn::detail {

/// Synchronous, borrowed occupancy of one stable grid snapshot. Neither operation
/// mutates the grid; empty() describes both static and dynamic occupancy exactly.
/// occupiedRowMask returns exactly the occupied x bits of one nonnegative,
/// page-aligned row, in increasing x order, with the same snapshot as occupied().
template <typename Occupancy>
concept ReadonlyVoxelOccupancy = requires(const Occupancy& occupancy, Int3 coordinate) {
    { occupancy.empty() } noexcept -> std::same_as<bool>;
    { occupancy.occupied(coordinate) } noexcept -> std::same_as<bool>;
    { occupancy.occupiedRowMask(coordinate) } noexcept -> std::same_as<VoxelPageLayout::RowMask>;
};

/// Visit only occupied cells from the existing page masks. Clip the first/last
/// page to the admitted x interval; preserve increasing-x leaf evaluation order.
/// Geometry, snapshot and numeric preconditions are those of voxelObstacleDistance.
template <ReadonlyVoxelOccupancy Occupancy>
[[nodiscard]] float voxelObstacleRowDistance(Vec3 position,
                                             Int3 row,
                                             float result,
                                             std::int32_t minimumX,
                                             std::int32_t maximumX,
                                             float voxelSize,
                                             Vec3 origin,
                                             const Occupancy& occupancy) {
    constexpr auto width = VoxelPageLayout::width;
    for (std::int32_t pageX = (minimumX / width) * width;; pageX += width) {
        row.x = pageX;
        auto mask = occupancy.occupiedRowMask(row);
        while (mask != 0) {
            const auto bit = static_cast<std::int32_t>(std::countr_zero(mask));
            const Int3 sample{pageX + bit, row.y, row.z};
            if (sample.x >= minimumX && sample.x <= maximumX)
                result = std::min(
                    result,
                    distance(position,
                             gridVoxelBounds(origin, voxelSize, sample).closestPoint(position)));
            mask &= static_cast<VoxelPageLayout::RowMask>(mask - 1U);
        }
        // Test before advancing so the terminal page cannot overflow int32.
        if (maximumX - pageX < width)
            return result;
    }
}

/// Exact obstacle fallback shared by point and cell-centre clearance queries.
/// Inputs: finite grid/point, positive voxel size, nonnegative finite upper bound
/// already clipped to the world boundary. The radius and coordinate offsets must
/// fit int32, as admitted by the owning field. Returns min(upper bound, distances
/// to occupied voxel boxes in that radius); no allocation, caching or retention.
/// Row rejection preserves the rounded distance decision, with an exact squared
/// threshold certificate before the original root; obstacle leaves are unchanged.
template <ReadonlyVoxelOccupancy Occupancy>
[[nodiscard]] float voxelObstacleDistance(Vec3 position,
                                          Int3 coordinate,
                                          float result,
                                          float voxelSize,
                                          Int3 dimensions,
                                          Vec3 origin,
                                          const Occupancy& occupancy) {
    if (occupancy.empty())
        return result;
    const auto radius = static_cast<std::int32_t>(std::ceil(result / voxelSize)) + 1;
    const auto minimumX = std::max(0, coordinate.x - radius);
    const auto maximumX = std::min(dimensions.x - 1, coordinate.x + radius);
    geometry_detail::RoundedDistanceThreshold threshold(result);
    for (std::int32_t z = -radius; z <= radius; ++z) {
        for (std::int32_t y = -radius; y <= radius; ++y) {
            const Int3 row = coordinate + Int3{0, y, z};
            if (row.y < 0 || row.z < 0 || row.y >= dimensions.y || row.z >= dimensions.z)
                continue;
            // The shared grid projection ignores x. Use the same subtraction and
            // dot kernel as distanceSquared, including its binary32 underflow.
            const Vec3 closest = gridVoxelRowClosestPoint(origin, voxelSize, row, position);
            const Vec3 displacement = position - closest;
            if (threshold.reachedBySquaredNorm(dot(displacement, displacement)))
                continue;
            const float previous = result;
            result = voxelObstacleRowDistance(
                position, row, result, minimumX, maximumX, voxelSize, origin, occupancy);
            if (result != previous)
                threshold = geometry_detail::RoundedDistanceThreshold(result);
        }
    }
    return result;
}

} // namespace rgn::detail
