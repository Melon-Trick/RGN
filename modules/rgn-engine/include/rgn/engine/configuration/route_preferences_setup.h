#pragma once
#include <rgn/planning/core/route_preferences.h>
namespace rgn {
/// Value-owned route preferences configured inside NavigationAgentSetup.
/// Setters record soft cost/clearance preferences; they do not grant traversal
/// capabilities or run a query. Setters do not validate; consuming operations
/// apply the RoutePreferences validity contract.
class RoutePreferencesSetup final {
public:
    /// Additional preferred clearance beyond the body's radius, in world distance units.
    RoutePreferencesSetup& extraClearance(float value) {
        value_.extraClearance = value;
        return *this;
    }
    /// Nonnegative weight for clearance in route selection; zero disables this preference.
    RoutePreferencesSetup& clearanceWeight(float value) {
        value_.clearanceWeight = value;
        return *this;
    }
    /// Nonnegative slope-cost weight; zero adds no slope preference.
    RoutePreferencesSetup& slopeWeight(float value) {
        value_.slopeWeight = value;
        return *this;
    }
    /// Nonnegative action-cost weight; action support still comes from traversal policy.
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
