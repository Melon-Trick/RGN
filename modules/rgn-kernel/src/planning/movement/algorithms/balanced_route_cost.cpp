// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/route_costs.h"

namespace rgn::movement_detail {
double
balancedRouteCost(double duration, double clearance, double desired, double weight) noexcept {
    // One additive elapsed-time term and one weighted clearance penalty.
    // O(1) arithmetic/storage per edge, separate from the host's query.
    return duration + weight * clearanceRouteCost(duration, clearance, desired);
}
} // namespace rgn::movement_detail
