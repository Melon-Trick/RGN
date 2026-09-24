#pragma once

#include <beyond_the_stars/world/spatial/paged_voxel_counter.h>
#include <beyond_the_stars/world/spatial/paged_voxel_set.h>

#include <cstddef>

namespace beyond_the_stars::detail {

class VolumeOccupancyView final {
public:
    VolumeOccupancyView(const PagedVoxelSet& staticOccupancy,
                        const PagedVoxelCounter& dynamicOccupancy) noexcept
        : staticOccupancy_(&staticOccupancy), dynamicOccupancy_(&dynamicOccupancy) {}

    [[nodiscard]] bool occupied(Int3 coordinate) const noexcept {
        return staticOccupancy_->contains(coordinate) || dynamicOccupancy_->contains(coordinate);
    }

    /// Exact O(1) emptiness of the currently retained static and dynamic occupancy.
    /// No cached verdict survives a mutation or a different copy-on-write snapshot.
    [[nodiscard]] bool empty() const noexcept {
        return staticOccupancy_->size() == 0 && dynamicOccupancy_->size() == 0;
    }

    [[nodiscard]] std::size_t size() const {
        std::size_t result = staticOccupancy_->size();
        dynamicOccupancy_->forEach([&](Int3 coordinate, std::size_t count) {
            result +=
                static_cast<std::size_t>(count > 0 && !staticOccupancy_->contains(coordinate));
        });
        return result;
    }

    template <typename Visitor>
    void forEachOccupied(Visitor&& visitor) const {
        staticOccupancy_->forEach(visitor);
        dynamicOccupancy_->forEach([&](Int3 coordinate, std::size_t count) {
            if (count > 0 && !staticOccupancy_->contains(coordinate))
                visitor(coordinate);
        });
    }

private:
    const PagedVoxelSet* staticOccupancy_{};
    const PagedVoxelCounter* dynamicOccupancy_{};
};

} // namespace beyond_the_stars::detail
