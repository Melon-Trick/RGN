// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/route_costs.h"
#include <algorithm>

namespace rgn::movement_detail {
double clearanceRouteCost(double duration, double clearance, double desired) noexcept {
    // Time-weighted relative shortfall. The whole-phase lower bound is
    // conservative within a phase. O(1) work and storage per scored edge,
    // excluding the host's clearance query. Wide passages saturate at zero.
    return duration * (std::max(0.0, desired - clearance) / desired);
}
} // namespace rgn::movement_detail
