// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/route_costs.h"

namespace rgn::movement_detail {
double fastestRouteCost(double duration) noexcept {
    // Elapsed time is additive over sequential phases. Use the actual
    // prepared duration in O(1) time and storage with no geometry lookup.
    return duration;
}
} // namespace rgn::movement_detail
