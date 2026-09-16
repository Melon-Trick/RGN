#pragma once
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cmath>

namespace beyond_the_stars {
/// Soft route decisions. Zero weights preserve distance-based decisions; no capability is granted.
struct RoutePreferences {
    float extraClearance{};
    float clearanceWeight{};
    float slopeWeight{};
    float actionWeight{};
    [[nodiscard]] bool valid() const noexcept {
        return std::isfinite(extraClearance) && extraClearance >= 0
               && std::isfinite(clearanceWeight) && clearanceWeight >= 0
               && std::isfinite(slopeWeight) && slopeWeight >= 0 && std::isfinite(actionWeight)
               && actionWeight >= 0;
    }
    void apply(QueryOptions& options, float bodyRadius) const {
        auto& t = options.traversal;
        if (extraClearance > 0)
            t.preferredClearance = std::max(t.preferredClearance, bodyRadius + extraClearance);
        t.clearanceWeight = std::max(t.clearanceWeight, clearanceWeight);
        t.slopeWeight = std::max(t.slopeWeight, slopeWeight);
        t.actionWeight = std::max(t.actionWeight, actionWeight);
    }
};
} // namespace beyond_the_stars
