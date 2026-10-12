#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <limits>

namespace rgn::geometry_detail {
/// Widen before subtraction so valid float world positions do not overflow.
inline double distanceDouble(Vec3 a, Vec3 b) noexcept {
    return std::hypot(static_cast<double>(a.x) - static_cast<double>(b.x),
                      static_cast<double>(a.y) - static_cast<double>(b.y),
                      static_cast<double>(a.z) - static_cast<double>(b.z));
}

/// Equivalent to sqrt(squaredDistance) >= threshold, including rounded ties and
/// underflow, for a nonnegative finite binary32 threshold. squaredDistance is
/// the existing binary32 squared norm, not a widened/reassociated norm. No
/// allocation or borrowed state; floating exception flags are not an
/// output. Binary64 holds the exact product of any finite binary32 threshold.
/// Certify only rejection; otherwise retain the original rounded square root.
/// The exact threshold square is computed once per value, independent of rounding mode.
class RoundedDistanceThreshold final {
    static_assert(std::numeric_limits<float>::radix == 2 && std::numeric_limits<double>::radix == 2
                  && std::numeric_limits<double>::digits >= 2 * std::numeric_limits<float>::digits
                  && std::numeric_limits<double>::max_exponent
                         >= 2 * std::numeric_limits<float>::max_exponent
                  && std::numeric_limits<double>::min_exponent - std::numeric_limits<double>::digits
                         <= 2
                                * (std::numeric_limits<float>::min_exponent
                                   - std::numeric_limits<float>::digits));
    float value_;
    double squared_;

public:
    explicit RoundedDistanceThreshold(float threshold) noexcept
        : value_(threshold),
          squared_(static_cast<double>(threshold) * static_cast<double>(threshold)) {}

    [[nodiscard]] bool reachedBySquaredNorm(float squaredDistance) const noexcept {
        return static_cast<double>(squaredDistance) >= squared_
               || std::sqrt(squaredDistance) >= value_;
    }
};
} // namespace rgn::geometry_detail
