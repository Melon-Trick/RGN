#pragma once

#include <rgn/world/clearance/volume_clearance_field.h>
#include <rgn/world/hierarchy/volume_hierarchy.h>
#include <rgn/world/occupancy/volume_occupancy_view.h>
#include <rgn/world/spatial/paged_voxel_counter.h>
#include <rgn/world/spatial/paged_voxel_set.h>
#include <rgn/world/volume/volume.h>

namespace rgn {

// One coherent navigation generation. Snapshots share this object; each mutation prepares
// a replacement before publication. Paged storage shares data untouched by the transaction.
struct Volume::State {
    State(Aabb volumeBounds,
          Aabb navigationBounds,
          Int3 dimensions,
          float voxelSize,
          std::uint64_t maximumPropagatedVoxelCount,
          float maximumPropagatedDistance)
        : clearanceField(volumeBounds,
                         navigationBounds,
                         dimensions,
                         voxelSize,
                         maximumPropagatedVoxelCount,
                         maximumPropagatedDistance) {}

    State(const State&) = default;
    State& operator=(const State&) = delete;
    State(State&&) = delete;
    State& operator=(State&&) = delete;
    ~State() = default;

    PagedVoxelSet occupied;
    PagedVoxelCounter dynamicOcclusionCounts;
    detail::VolumeHierarchy hierarchy;
    detail::VolumeClearanceField clearanceField;
    std::uint64_t revision{1};
    std::uint64_t fullHierarchyRebuildCount{};
    std::uint64_t incrementalHierarchyUpdateCount{};
    std::size_t lastIncrementalHierarchyNodesTouched{};

    [[nodiscard]] detail::VolumeOccupancyView occupancyView() const noexcept {
        return {occupied, dynamicOcclusionCounts};
    }
};

} // namespace rgn
