#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/occupancy/volume_occupancy_view.h>

#include <cstddef>
#include <optional>
#include <vector>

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
    [[nodiscard]] std::vector<Int3>
    freeNeighbours(Int3 coordinate, int connectivity = 26, float radius = 0.0F) const;
    [[nodiscard]] std::optional<Int3>
    closestFree(Vec3 point, float radius = 0.0F, std::size_t maximumVisited = 100'000) const;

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
