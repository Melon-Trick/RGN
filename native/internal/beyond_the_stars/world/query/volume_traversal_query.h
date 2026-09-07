#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/occupancy/volume_occupancy_view.h>

#include <cstddef>
#include <memory_resource>
#include <optional>
#include <span>

namespace beyond_the_stars::detail {

class VolumeClearanceField;

class VolumeTraversalQuery final {
public:
    VolumeTraversalQuery(Aabb volumeBounds,
                         Aabb navigationBounds,
                         Int3 dimensions,
                         float voxelSize,
                         VolumeOccupancyView occupancy,
                         VolumeClearanceField& clearanceField) noexcept;

    [[nodiscard]] bool contains(Int3 coordinate) const noexcept;
    [[nodiscard]] bool occupied(Int3 coordinate) const noexcept;
    [[nodiscard]] std::optional<Int3> worldToVoxel(Vec3 point) const noexcept;
    [[nodiscard]] bool traversable(Int3 coordinate, float radius = 0.0F) const;
    [[nodiscard]] std::span<const Int3> freeNeighbours(Int3 coordinate,
                                                       std::span<Int3, 26> storage,
                                                       int connectivity = 26,
                                                       float radius = 0.0F) const;
    [[nodiscard]] std::optional<Int3> closestFree(Vec3 point,
                                                  float radius,
                                                  std::size_t maximumVisited,
                                                  std::pmr::memory_resource* scratch) const;

    [[nodiscard]] Int3 dimensions() const noexcept {
        return dimensions_;
    }

private:
    Aabb volumeBounds_{};
    Aabb navigationBounds_{};
    Int3 dimensions_{};
    float voxelSize_{};
    VolumeOccupancyView occupancy_;
    VolumeClearanceField* clearanceField_{};
};

} // namespace beyond_the_stars::detail
