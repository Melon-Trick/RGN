#include <rgn/framework/math/binary32_plane_intersection.h>
#include <rgn/framework/math/detail/binary64_interval.h>
#include <rgn/framework/math/detail/bounded_dyadic.h>
#include <rgn/framework/math/nonnegative_float_bounds.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace rgn::framework_detail {
namespace {
static_assert(sizeof(float) == sizeof(std::uint32_t) && std::numeric_limits<float>::is_iec559
              && std::numeric_limits<float>::digits == 24);
constexpr int minimumPower =
    std::numeric_limits<float>::min_exponent - std::numeric_limits<float>::digits;
// Six degree-two terms cover N-midpoint*D. Binary32 factors have powers >=-149,
// midpoints >=-150, magnitudes <2^128. Six products have magnitude <2^259 and
// common power >=-299: 558 coefficient bits suffice; one spare limb permits a
// temporary multiplication/shift carry in the existing dyadic implementation.
constexpr std::size_t coefficientBits =
    2 * (std::numeric_limits<float>::max_exponent - minimumPower) + 4;
constexpr std::size_t words =
    (coefficientBits + dyadic_detail::wordBits - 1) / dyadic_detail::wordBits + 1;
using Exact = dyadic_detail::Dyadic<words>;
using interval_detail::Interval;
constexpr std::uint32_t signBit = std::uint32_t{1} << 31U;

std::uint32_t key(float value) noexcept {
    const auto bits = std::bit_cast<std::uint32_t>(value);
    return bits & signBit ? ~bits : bits ^ signBit;
}
float value(std::uint32_t ordered) noexcept {
    return std::bit_cast<float>(ordered & signBit ? ordered ^ signBit : ~ordered);
}

float rounded(const Exact& numerator, const Exact& denominator, float low, float high) {
    if (numerator.sign() == 0)
        return 0;
    auto first = key(low), last = key(high);
    const int direction = denominator.sign();
    // Search the finite binary32 lattice, not a configurable iteration budget.
    // At most uint32 digits (32) midpoint comparisons; each is exact. Adjacent
    // float midpoints have <=25 significant bits, so their binary64 sum/half is
    // exact, including subnormals. The search never crosses a finite endpoint.
    while (first < last) {
        const auto middle = first + (last - first) / 2;
        const float left = value(middle), right = value(middle + 1);
        const double midpoint = (static_cast<double>(left) + static_cast<double>(right)) * .5;
        const int side = (numerator - Exact(midpoint) * denominator).sign() * direction;
        if (side == 0)
            return (std::bit_cast<std::uint32_t>(left) & 1U) == 0 ? left : right;
        if (side < 0)
            last = middle;
        else
            first = middle + 1;
    }
    return value(first);
}
} // namespace

std::optional<Binary32PlaneIntersection> Binary32PlaneIntersection::admit() noexcept {
    if (!NonnegativeFloatBounds::supported())
        return std::nullopt;
    volatile float tiny = std::numeric_limits<float>::denorm_min(), one = 1;
    if (std::bit_cast<std::uint32_t>(tiny * one) != 1U)
        return std::nullopt;
    return Binary32PlaneIntersection{};
}

std::optional<float> Binary32PlaneIntersection::coordinate(
    float axisA, float axisB, float valueA, float valueB, float plane) const noexcept {
    if (!std::isfinite(axisA) || !std::isfinite(axisB) || !std::isfinite(valueA)
        || !std::isfinite(valueB) || !std::isfinite(plane) || axisA == axisB
        || plane < std::min(axisA, axisB) || plane > std::max(axisA, axisB))
        return std::nullopt;
    if (plane == axisA || valueA == valueB)
        return valueA;
    if (plane == axisB)
        return valueB;
    // Products of two binary32 values are exact finite binary64 values (<=48
    // significant bits). Reuse outward intervals for the remaining sums and
    // quotient. Equal rounded endpoint images certify the result immediately.
    // Ambiguity uses the shared fixed dyadic engine, never another bigint or
    // a rounded determinant sign. For F=32 lattice bits and W=19 fixed limbs,
    // worst time O(F*W^2), scratch O(W), retained space zero; the interval path
    // is O(1). No heap/callback/clock or reclamation costs. Caller clipping,
    // traversal/admission and floating-environment checks keep their costs.
    // This is a robustness repair, not an asymptotic or measured speedup claim.
    const double a = static_cast<double>(axisA), b = static_cast<double>(axisB),
                 x = static_cast<double>(valueA), y = static_cast<double>(valueB),
                 p = static_cast<double>(plane);
    auto numerator = Interval::point(y * a) - Interval::point(x * b)
                     + Interval::point(p) * (Interval::point(x) - Interval::point(y));
    auto denominator = Interval::point(a) - Interval::point(b);
    if (a < b) {
        numerator = Interval::point(0) - numerator;
        denominator = Interval::point(0) - denominator;
    }
    const auto ratio = numerator / denominator;
    const double minimum = std::min(x, y), maximum = std::max(x, y);
    float low = static_cast<float>(minimum), high = static_cast<float>(maximum);
    if (ratio.valid()) {
        low = static_cast<float>(std::clamp(ratio.low, minimum, maximum));
        high = static_cast<float>(std::clamp(ratio.high, minimum, maximum));
        if (std::bit_cast<std::uint32_t>(low) == std::bit_cast<std::uint32_t>(high))
            return low;
    }
    try {
        const Exact exactNumerator =
            Exact(y) * Exact(a) - Exact(x) * Exact(b) + Exact(p) * (Exact(x) - Exact(y));
        return rounded(exactNumerator, Exact(a) - Exact(b), low, high);
    } catch (const dyadic_detail::UnsupportedArithmetic&) {
        return std::nullopt;
    }
}
} // namespace rgn::framework_detail
