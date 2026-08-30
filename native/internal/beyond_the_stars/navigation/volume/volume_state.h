#pragma once

#include <beyond_the_stars/navigation/clearance/volume_clearance_field.h>
#include <beyond_the_stars/navigation/hierarchy/volume_hierarchy.h>
#include <beyond_the_stars/navigation/occupancy/volume_occupancy_view.h>
#include <beyond_the_stars/navigation/paged_voxel_counter.h>
#include <beyond_the_stars/navigation/paged_voxel_set.h>
#include <beyond_the_stars/navigation/volume/volume.h>

namespace beyond_the_stars {

// One coherent navigation generation. Snapshots share this object and the
// live volume clones it exactly once before the first subsequent mutation.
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

    State(const State& other)
        : occupied(other.occupied), dynamicOcclusionCounts(other.dynamicOcclusionCounts),
          hierarchy(other.hierarchy), clearanceField(other.clearanceField),
          revision(other.revision), fullHierarchyRebuildCount(other.fullHierarchyRebuildCount),
          incrementalHierarchyUpdateCount(other.incrementalHierarchyUpdateCount),
          lastIncrementalHierarchyNodesTouched(other.lastIncrementalHierarchyNodesTouched) {}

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

} // namespace beyond_the_stars
