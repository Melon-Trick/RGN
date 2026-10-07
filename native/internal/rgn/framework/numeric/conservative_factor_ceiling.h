#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::numeric_detail {
// For finite minimum >= 0 and finite factor >= 1, return a finite ceiling
// between minimum and the exact real product of the two binary64 inputs.
// Factor one preserves all bits. Round-down conservatism also covers subnormal
// products; saturation is safe only when the rounded product overflows.
// Requires NonnegativeFloatBounds::supported() for the current thread throughout
// the operation. Admission owns that check; this pure helper does not change it.
inline double conservativeFactorCeiling(double minimum, double factor) noexcept {
    if (factor == 1.)
        return minimum;
    const auto product = minimum * factor;
    if (!std::isfinite(product))
        return std::numeric_limits<double>::max();
    return std::max(minimum, framework_detail::NonnegativeFloatBounds::down(product));
}
} // namespace rgn::numeric_detail
