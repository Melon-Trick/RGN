#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>
#include <BeyondTheStars/Navigation/Hierarchy/VolumeHierarchy.h>
#include <BeyondTheStars/Navigation/Occupancy/VolumeOccupancyView.h>
#include <BeyondTheStars/Navigation/PagedVoxelCounter.h>
#include <BeyondTheStars/Navigation/PagedVoxelSet.h>

namespace beyond_the_stars {

struct Volume::OccupancyDelta {
    struct StaticChange {
        Int3 coordinate{};
        bool occupied{};
    };

    struct DynamicChange {
        Int3 coordinate{};
        int delta{};
    };

    std::vector<StaticChange> staticChanges;
    std::vector<DynamicChange> dynamicChanges;
    std::size_t reportedChangeCount{};
    bool rebuildDerivedState{};
};

struct Volume::Storage {
    PagedVoxelSet occupied;
    PagedVoxelCounter dynamicOcclusionCounts;
    detail::VolumeHierarchy hierarchy;

    [[nodiscard]] detail::VolumeOccupancyView occupancyView() const noexcept {
        return {occupied, dynamicOcclusionCounts};
    }
};

} // namespace beyond_the_stars
