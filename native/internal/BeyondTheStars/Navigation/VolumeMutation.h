#pragma once

#include <BeyondTheStars/Navigation/NavigationData.h>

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

} // namespace beyond_the_stars
