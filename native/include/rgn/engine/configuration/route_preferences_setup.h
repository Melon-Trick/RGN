#pragma once
#include <rgn/planning/core/route_preferences.h>
namespace rgn {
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
} // namespace rgn
