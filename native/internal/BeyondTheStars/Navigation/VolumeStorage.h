#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

namespace beyond_the_stars {

struct Volume::Storage {
    std::unordered_set<Int3, Int3Hash> occupied;
    std::unordered_map<Int3, std::size_t, Int3Hash> dynamicOcclusionCounts;
    std::unordered_map<SpatialCode, std::uint64_t> leafMasks;
    std::vector<std::unordered_map<SpatialCode, std::uint8_t>>
        hierarchyChildMasks;
    std::vector<std::unordered_map<SpatialCode, std::uint8_t>>
        hierarchyFullChildMasks;
    std::vector<std::size_t> occupiedNodesPerLayer;
};

} // namespace beyond_the_stars
