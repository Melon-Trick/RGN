#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/clearance/volume_clearance_field.h>
#include <beyond_the_stars/world/geometry/voxel_grid_geometry.h>
#include <beyond_the_stars/world/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/world/query/volume_traversal_query.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <unordered_set>

namespace beyond_the_stars::detail {

VolumeTraversalQuery::VolumeTraversalQuery(Aabb volumeBounds,
                                           Aabb navigationBounds,
                                           Int3 dimensions,
                                           float voxelSize,
                                           VolumeOccupancyView occupancy,
                                           VolumeClearanceField& clearanceField) noexcept
    : volumeBounds_(volumeBounds), navigationBounds_(navigationBounds), dimensions_(dimensions),
      voxelSize_(voxelSize), occupancy_(occupancy), clearanceField_(&clearanceField) {}

bool VolumeTraversalQuery::contains(Int3 coordinate) const noexcept {
    return gridContains(dimensions_, coordinate);
}

bool VolumeTraversalQuery::occupied(Int3 coordinate) const noexcept {
    return !contains(coordinate) || occupancy_.occupied(coordinate);
}

std::optional<Int3> VolumeTraversalQuery::worldToVoxel(Vec3 point) const noexcept {
    return gridWorldToVoxel(navigationBounds_, voxelSize_, dimensions_, point);
}

bool VolumeTraversalQuery::traversable(Int3 coordinate, float radius) const {
    if (!std::isfinite(radius) || !contains(coordinate)
        || !volumeBounds_.contains(gridVoxelCenter(navigationBounds_.min, voxelSize_, coordinate))
        || occupancy_.occupied(coordinate))
        return false;
    radius = std::max(0.0F, radius);
    if (radius == 0.0F)
        return true;
    const float margin = std::max(voxelSize_ * 1.0e-4F, std::numeric_limits<float>::epsilon());
    return clearanceField_->clearance(coordinate, radius + margin, occupancy_) > radius;
}

std::span<const Int3> VolumeTraversalQuery::freeNeighbours(Int3 coordinate,
                                                           std::span<Int3, 26> storage,
                                                           int connectivity,
                                                           float radius) const {
    if (!contains(coordinate) || !std::isfinite(radius))
        return {};
    connectivity = connectivity == 6 || connectivity == 18 ? connectivity : 26;
    std::size_t count{};
    for (std::int32_t z = -1; z <= 1; ++z)
        for (std::int32_t y = -1; y <= 1; ++y)
            for (std::int32_t x = -1; x <= 1; ++x) {
                const int axes =
                    static_cast<int>(x != 0) + static_cast<int>(y != 0) + static_cast<int>(z != 0);
                if (axes == 0 || (connectivity == 6 && axes != 1)
                    || (connectivity == 18 && axes == 3))
                    continue;
                const Int3 neighbour = coordinate + Int3{x, y, z};
                if (traversable(neighbour, radius))
                    storage[count++] = neighbour;
            }
    return storage.first(count);
}

std::optional<Int3> VolumeTraversalQuery::closestFree(Vec3 point,
                                                      float radius,
                                                      std::size_t maximumVisited,
                                                      std::pmr::memory_resource* scratch) const {
    if (!point.finite() || !std::isfinite(radius) || maximumVisited == 0)
        return std::nullopt;
    const auto origin = worldToVoxel(navigationBounds_.closestPoint(point));
    if (!origin)
        return std::nullopt;

    // The overwhelmingly common query starts on free support. Preserve the bounded BFS for
    // blocked origins, but do not construct its queue/set when no exploration is necessary.
    if (traversable(*origin, radius))
        return origin;

    auto* resource = scratch ? scratch : std::pmr::get_default_resource();
    std::pmr::deque<Int3> pending(resource);
    std::pmr::unordered_set<Int3, Int3Hash> visited(resource);
    pending.push_back(*origin);
    visited.insert(*origin);
    while (!pending.empty()) {
        const Int3 current = pending.front();
        pending.pop_front();
        if (traversable(current, radius))
            return current;
        for (const Int3 direction : cardinalVoxelDirections) {
            if (visited.size() >= maximumVisited)
                break;
            const Int3 next = current + direction;
            if (contains(next) && visited.insert(next).second)
                pending.push_back(next);
        }
    }
    return std::nullopt;
}

} // namespace beyond_the_stars::detail
