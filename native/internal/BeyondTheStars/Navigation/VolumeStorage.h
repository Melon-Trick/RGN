#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>
#include <BeyondTheStars/Navigation/PagedVoxelCounter.h>
#include <BeyondTheStars/Navigation/PagedVoxelSet.h>
#include <BeyondTheStars/Navigation/PagedSpatialMap.h>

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
    PagedSpatialMap<std::uint64_t> leafMasks;
    std::vector<PagedSpatialMap<std::uint8_t>> hierarchyChildMasks;
    std::vector<PagedSpatialMap<std::uint8_t>> hierarchyFullChildMasks;
    std::vector<std::size_t> occupiedNodesPerLayer;
};

} // namespace beyond_the_stars
