#pragma once
#include <beyond_the_stars/planning/tactical/navigation_tactical_reasoning.h>

#include <span>
#include <utility>

namespace beyond_the_stars {
/// Fluent value setup, shared by all tactical entry points.
class TacticalSetup final {
public:
    TacticalSetup& maximumEnumeratedVoxels(std::size_t value) {
        value_.maximumEnumeratedVoxels = value;
        return *this;
    }
    TacticalSetup& maximumRegions(std::size_t value) {
        value_.maximumRegions = value;
        return *this;
    }
    TacticalSetup& maximumVisibilityPairs(std::size_t value) {
        value_.maximumVisibilityPairs = value;
        return *this;
    }
    TacticalSetup& buildVisibility(bool value) {
        value_.buildVisibility = value;
        return *this;
    }
    [[nodiscard]] TacticalBuildSettings settings() const {
        return value_;
    }

private:
    TacticalBuildSettings value_;
};
template <class Configure>
[[nodiscard]] TacticalBuildSettings tacticalBuildSettings(Configure&& configure) {
    TacticalSetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
/// Fluent value setup, shared by all tactical entry points.
class TacticalQuerySetup final {
public:
    TacticalQuerySetup& origin(Vec3 value) {
        value_.origin = value;
        return *this;
    }
    TacticalQuerySetup& observers(std::span<const Vec3> value) {
        value_.observers.assign(value.begin(), value.end());
        return *this;
    }
    TacticalQuerySetup& visibility(VisibilityPreference value) {
        value_.visibility = value;
        return *this;
    }
    TacticalQuerySetup& distanceWeight(float value) {
        value_.distanceWeight = value;
        return *this;
    }
    TacticalQuerySetup& visibilityWeight(float value) {
        value_.visibilityWeight = value;
        return *this;
    }
    TacticalQuerySetup& spaceWeight(float value) {
        value_.spaceWeight = value;
        return *this;
    }
    TacticalQuerySetup& maximumResults(std::size_t value) {
        value_.maximumResults = value;
        return *this;
    }
    [[nodiscard]] TacticalQuery settings() const {
        return value_;
    }

private:
    TacticalQuery value_;
};
template <class Configure>
[[nodiscard]] TacticalQuery tacticalQuery(Configure&& configure) {
    TacticalQuerySetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
