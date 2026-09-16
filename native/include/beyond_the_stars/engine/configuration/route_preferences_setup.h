#pragma once
#include <beyond_the_stars/planning/core/route_preferences.h>
namespace beyond_the_stars {
class RoutePreferencesSetup final {
public:
    RoutePreferencesSetup& extraClearance(float value) {
        value_.extraClearance = value;
        return *this;
    }
    RoutePreferencesSetup& clearanceWeight(float value) {
        value_.clearanceWeight = value;
        return *this;
    }
    RoutePreferencesSetup& slopeWeight(float value) {
        value_.slopeWeight = value;
        return *this;
    }
    RoutePreferencesSetup& actionWeight(float value) {
        value_.actionWeight = value;
        return *this;
    }

private:
    friend class NavigationAgentSetup;
    explicit RoutePreferencesSetup(RoutePreferences value) : value_(value) {}
    RoutePreferences value_;
};
} // namespace beyond_the_stars
