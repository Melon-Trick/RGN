#pragma once

#include <rgn/world/geometry/voxel_grid_geometry.h>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstdint>

namespace rgn::detail {

/// Synchronous, borrowed occupancy of one stable grid snapshot. Neither operation
/// mutates the grid; empty() describes both static and dynamic occupancy exactly.
template <typename Occupancy>
concept ReadonlyVoxelOccupancy = requires(const Occupancy& occupancy, Int3 coordinate) {
    { occupancy.empty() } noexcept -> std::same_as<bool>;
    { occupancy.occupied(coordinate) } noexcept -> std::same_as<bool>;
};

/// Exact obstacle fallback shared by point and cell-centre clearance queries.
/// Inputs: finite grid/point, positive voxel size, nonnegative finite upper bound
/// already clipped to the world boundary. The radius and coordinate offsets must
/// fit int32, as admitted by the owning field. Returns min(upper bound, distances
/// to occupied voxel boxes in that radius); no allocation, caching or retention.
/// Uses the same rounded distance kernel for row bounds and obstacle leaves.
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
    for (std::int32_t z = -radius; z <= radius; ++z) {
        for (std::int32_t y = -radius; y <= radius; ++y) {
            const Int3 row = coordinate + Int3{0, y, z};
            if (row.y < 0 || row.z < 0 || row.y >= dimensions.y || row.z >= dimensions.z)
                continue;
            auto closest = gridVoxelBounds(origin, voxelSize, row).closestPoint(position);
            // Every box in this row has the same y/z projection. Zeroing the x
            // displacement gives a rounded lower bound using the SAME distance
            // arithmetic, including underflow. Raw axis deltas are insufficient.
            closest.x = position.x;
            const float rowDistance = distance(position, closest);
            if (rowDistance >= result)
                continue;
            for (std::int32_t x = -radius; x <= radius; ++x) {
                const Int3 sample = coordinate + Int3{x, y, z};
                if (!gridContains(dimensions, sample) || !occupancy.occupied(sample))
                    continue;
                result = std::min(
                    result,
                    distance(position,
                             gridVoxelBounds(origin, voxelSize, sample).closestPoint(position)));
                if (rowDistance >= result)
                    break;
            }
        }
    }
    return result;
}

} // namespace rgn::detail
