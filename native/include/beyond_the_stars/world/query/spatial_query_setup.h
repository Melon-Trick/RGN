#pragma once
#include <beyond_the_stars/world/query/navigation_spatial_query.h>

#include <utility>

namespace beyond_the_stars {
/// Value configuration shared by scalar, batch and sampling queries.
class SpatialQuerySetup final {
public:
    SpatialQuerySetup& agentRadius(float value) {
        value_.agentRadius = value;
        return *this;
    }
    SpatialQuerySetup& maximumProjectionDistance(float value) {
        value_.maximumProjectionDistance = value;
        return *this;
    }
    SpatialQuerySetup& maximumVisitedVoxels(std::size_t value) {
        value_.maximumVisitedVoxels = value;
        return *this;
    }
    SpatialQuerySetup& randomAttemptBudget(std::size_t value) {
        value_.randomAttemptBudget = value;
        return *this;
    }
    SpatialQuerySetup& randomSeed(std::uint64_t value) {
        value_.randomSeed = value;
        return *this;
    }
    SpatialQuerySetup& scratch(std::pmr::memory_resource* value) {
        value_.scratch = value;
        return *this;
    }
    [[nodiscard]] NavigationSpatialQuerySettings settings() const {
        return value_;
    }

private:
    NavigationSpatialQuerySettings value_;
};
template <class Configure>
[[nodiscard]] NavigationSpatialQuerySettings spatialQuerySettings(Configure&& configure) {
    SpatialQuerySetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
