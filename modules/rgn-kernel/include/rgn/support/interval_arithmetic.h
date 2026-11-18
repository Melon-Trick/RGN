// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace rgn::interval_detail {
// Narrow scalar arithmetic shared by curve bounds and the independent
// force-driven test host. Each operation: O(1) time/space, no allocation or
// callback. Finite IEC 559 binary doubles, gradual underflow, no fast-math.
// One representable outward step includes rounding. Exact zero identities
// preserve inclusion AND exact constant planes, without a geometric epsilon.
struct Interval {
    double lo, hi;
    bool valid() const {
        return std::isfinite(lo) && std::isfinite(hi) && lo <= hi;
    }
};
inline double down(double value) {
    return std::nextafter(value, -std::numeric_limits<double>::infinity());
}
inline double up(double value) {
    return std::nextafter(value, std::numeric_limits<double>::infinity());
}
inline Interval invalid() {
    return {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()};
}
inline bool zero(Interval value) {
    return value.lo == 0 && value.hi == 0;
}
inline Interval add(Interval a, Interval b) {
    if (!a.valid() || !b.valid())
        return invalid();
    if (zero(a))
        return b;
    if (zero(b))
        return a;
    return {down(a.lo + b.lo), up(a.hi + b.hi)};
}
inline Interval mul(Interval a, Interval b) {
    if (!a.valid() || !b.valid())
        return invalid();
    if (zero(a) || zero(b))
        return {0, 0};
    if (b.lo >= 0) {
        // With a nonnegative factor, the product is monotone in a. At each
        // endpoint of a, its sign selects the extremizing endpoint of b.
        // Two products and two finite checks replace four of each. The
        // discarded corners lie between the extrema, so overflow detection
        // and the same two outward steps are preserved. O(1) time and
        // scratch, no allocation, retained state, or change to work credits.
        const double low = a.lo * (a.lo < 0 ? b.hi : b.lo);
        const double high = a.hi * (a.hi < 0 ? b.lo : b.hi);
        if (!std::isfinite(low) || !std::isfinite(high))
            return invalid();
        return {down(low), up(high)};
    }
    const std::array values{a.lo * b.lo, a.lo * b.hi, a.hi * b.lo, a.hi * b.hi};
    if (!std::all_of(values.begin(), values.end(), [](double v) { return std::isfinite(v); }))
        return invalid();
    return {down(*std::min_element(values.begin(), values.end())),
            up(*std::max_element(values.begin(), values.end()))};
}
inline Interval translated(Interval value, double origin) {
    return add(value, {origin, origin});
}
} // namespace rgn::interval_detail
