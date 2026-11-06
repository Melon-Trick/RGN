// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once

namespace rgn::steering_detail {
// For finite positive inputs, h < 2*T avoids a marginal or unstable pole in
// the unsaturated linear velocity-ramp model. O(1) work and storage, no
// allocations. Neither doubling T nor halving h is needed, so the comparison
// avoids overflow and rounding h/2 up to T for subnormals. The subtraction
// is exact for T < h < 2*T with gradual underflow (Sterbenz's lemma).
inline bool compatibleResponse(double interval, double response) noexcept {
    return interval <= response || interval - response < response;
}
} // namespace rgn::steering_detail
