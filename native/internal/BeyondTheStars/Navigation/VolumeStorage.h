#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>
#include <BeyondTheStars/Navigation/PagedVoxelSet.h>

namespace beyond_the_stars {

struct Volume::OccupancyDelta {
    struct StaticChange {
        Int3 coordinate{};
        bool occupied{};
    };

    std::vector<StaticChange> staticChanges;
    std::optional<std::unordered_map<Int3, std::size_t, Int3Hash>>
        dynamicCounts;
    std::vector<Int3> dynamicTouched;
    std::size_t reportedChangeCount{};
    bool rebuildDerivedState{};
};

struct Volume::Storage {
    PagedVoxelSet occupied;
    std::unordered_map<Int3, std::size_t, Int3Hash> dynamicOcclusionCounts;
    std::unordered_map<SpatialCode, std::uint64_t> leafMasks;
    std::vector<std::unordered_map<SpatialCode, std::uint8_t>>
        hierarchyChildMasks;
    std::vector<std::unordered_map<SpatialCode, std::uint8_t>>
        hierarchyFullChildMasks;
    std::vector<std::size_t> occupiedNodesPerLayer;
};

} // namespace beyond_the_stars
