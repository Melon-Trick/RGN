#pragma once

#include <rgn/world/spatial/paged_voxel_counter.h>
#include <rgn/world/spatial/paged_voxel_set.h>

#include <cstddef>

namespace rgn::detail {

class VolumeOccupancyView final {
public:
    VolumeOccupancyView(const PagedVoxelSet& staticOccupancy,
                        const PagedVoxelCounter& dynamicOccupancy) noexcept
        : staticOccupancy_(&staticOccupancy), dynamicOccupancy_(&dynamicOccupancy) {}

    [[nodiscard]] bool occupied(Int3 coordinate) const noexcept {
        return staticOccupancy_->contains(coordinate) || dynamicOccupancy_->contains(coordinate);
    }

    /// Union of static bits and nonzero dynamic counts in one page-aligned x row.
    /// Same stable borrowed snapshot as occupied(); duplicate owners yield one bit.
    [[nodiscard]] VoxelPageLayout::RowMask occupiedRowMask(Int3 rowStart) const noexcept {
        return static_cast<VoxelPageLayout::RowMask>(staticOccupancy_->occupiedRowMask(rowStart)
                                                   | dynamicOccupancy_->occupiedRowMask(rowStart));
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

} // namespace rgn::detail
