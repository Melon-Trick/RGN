#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace rgn::framework_detail {
/// Exact sum of two finite nonnegative binary64 values; absent on inexactness,
/// overflow or unsupported arithmetic. IEEE rounding modes are preserved;
/// floating status flags may be raised. Gradual subnormals are required.
/// For two fixed-width operands: O(1) time/auxiliary space, no allocation,
/// retained state or callbacks. This is a value proof, not a speedup claim.
/// Sterbenz: larger <= sum <= 2*larger, so sum-larger is EXACT in every supported
/// rounding mode. It equals smaller iff the original addition was exact. Testing
/// merely (sum-left)==right fails when right swallows left; order by magnitude.
inline std::optional<double> exactNonnegativeSum(double left, double right) noexcept {
#if defined(__FAST_MATH__)
    static_cast<void>(left);
    static_cast<void>(right);
    return std::nullopt;
#else
    if (!std::numeric_limits<double>::is_iec559 || std::numeric_limits<double>::radix != 2
        || std::numeric_limits<double>::digits != 53 || !NonnegativeFloatBounds::valid(left)
        || !NonnegativeFloatBounds::valid(right)
        || !NonnegativeFloatBounds::gradualSubnormals<double>())
        return std::nullopt;
    const double sum = left + right;
    if (!std::isfinite(sum) || sum - std::max(left, right) != std::min(left, right))
        return std::nullopt;
    return sum;
#endif
}
} // namespace rgn::framework_detail
