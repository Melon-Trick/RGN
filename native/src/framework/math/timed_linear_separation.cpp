#include <rgn/framework/math/detail/binary64_interval.h>
#include <rgn/framework/math/detail/bounded_dyadic.h>
#include <rgn/framework/math/nonnegative_float_bounds.h>
#include <rgn/framework/math/normal_float_neighbor.h>
#include <rgn/framework/math/timed_linear_separation.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace rgn::framework_detail {
namespace {
template <std::size_t Words>
using Number = dyadic_detail::Dyadic<Words>;
template <std::size_t Words>
using Vector = std::array<Number<Words>, 3>;
bool finite(double value) noexcept {
    return ((std::bit_cast<std::uint64_t>(value) >> 52U) & 2047U) != 2047U;
}
bool valid(const TimedLinearPoint& point) noexcept {
    return finite(point.seconds) && std::ranges::all_of(point.position, finite);
}
// Integer ordering also preserves subnormal inputs when the caller enables DAZ.
// Both signed zeros represent the same real value. O(1), no floating arithmetic.
bool less(double a, double b) noexcept {
    const auto left = std::bit_cast<std::uint64_t>(a);
    const auto right = std::bit_cast<std::uint64_t>(b);
    constexpr auto sign = std::uint64_t{1} << 63U;
    if (((left | right) & ~sign) == 0)
        return false;
    if ((left ^ right) & sign)
        return (left & sign) != 0;
    return (left & sign) ? left > right : left < right;
}
double overlapBegin(const TimedLinearPoint& a, const TimedLinearPoint& c) noexcept {
    return less(a.seconds, c.seconds) ? c.seconds : a.seconds;
}
double overlapEnd(const TimedLinearPoint& b, const TimedLinearPoint& d) noexcept {
    return less(b.seconds, d.seconds) ? b.seconds : d.seconds;
}
bool validComparison(const TimedLinearPoint& a,
                     const TimedLinearPoint& b,
                     const TimedLinearPoint& c,
                     const TimedLinearPoint& d,
                     LinearRadiusSum radius) noexcept {
    return valid(a) && valid(b) && valid(c) && valid(d) && finite(radius.first)
           && finite(radius.second) && !less(radius.first, 0) && !less(radius.second, 0)
           && less(a.seconds, b.seconds) && less(c.seconds, d.seconds)
           && less(overlapBegin(a, c), overlapEnd(b, d));
}
template <std::size_t Words>
Number<Words> dot(const Vector<Words>& a, const Vector<Words>& b) {
    Number<Words> result;
    for (std::size_t i = 0; i < a.size(); ++i)
        result = result + a[i] * b[i];
    return result;
}
template <std::size_t Words>
Vector<Words> difference(const Vector<Words>& a, const Vector<Words>& b) {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
template <std::size_t Words>
Vector<Words> cross(const Vector<Words>& a, const Vector<Words>& b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
template <std::size_t Words>
Vector<Words> scaledRelative(const TimedLinearPoint& a,
                             const TimedLinearPoint& b,
                             const TimedLinearPoint& c,
                             const TimedLinearPoint& d,
                             const Number<Words>& da,
                             const Number<Words>& dc,
                             double time) {
    const Number<Words> at = Number<Words>(b.seconds) - Number<Words>(time);
    const Number<Words> bt = Number<Words>(time) - Number<Words>(a.seconds);
    const Number<Words> ct = Number<Words>(d.seconds) - Number<Words>(time);
    const Number<Words> dt = Number<Words>(time) - Number<Words>(c.seconds);
    Vector<Words> result;
    for (std::size_t i = 0; i < result.size(); ++i)
        result[i] = (Number<Words>(a.position[i]) * at + Number<Words>(b.position[i]) * bt) * dc
                    - (Number<Words>(c.position[i]) * ct + Number<Words>(d.position[i]) * dt) * da;
    return result;
}
// The local lattice certificate bounds every coefficient of a homogeneous
// degree-D expression by D*(highestPower-lowestPower)+20 bits, D <= 12.
// Use one significand's worth of lattice spread when that proof fits; extremes
// retain the full IEEE representation. Both paths execute the identical DAG.
struct InputExtent {
    int low{1024}, high{-1074};
    void inspect(double value) noexcept {
        const auto bits = std::bit_cast<std::uint64_t>(value);
        const auto raw = static_cast<int>((bits >> 52U) & 2047U);
        const auto m =
            (bits & ((std::uint64_t{1} << 52U) - 1)) | (raw ? std::uint64_t{1} << 52U : 0);
        if (!m)
            return;
        const int power = raw ? raw - 1023 - 52 : -1074;
        low = std::min(low, power + std::countr_zero(m));
        high = std::max(high, power + 64 - std::countl_zero(m));
    }
};
inline constexpr std::size_t localWords = (12 * 53 + 20 + 31) / 32 + 1;

template <std::size_t Words>
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
int exactComparison(const TimedLinearPoint& a,
                    const TimedLinearPoint& b,
                    const TimedLinearPoint& c,
                    const TimedLinearPoint& d,
                    LinearRadiusSum radius) {
    // Keep the rare wide frame off the local path's stack; the compiler attribute
    // changes storage scheduling only. Primitive queries/filters never use this
    // annotation to skip arithmetic. For active B words: O(B^2) time, O(B) stack,
    // no heap or callback. Both widths use the same division-free expression.
    const double begin = overlapBegin(a, c), end = overlapEnd(b, d);
    const Number<Words> da = Number<Words>(b.seconds) - Number<Words>(a.seconds);
    const Number<Words> dc = Number<Words>(d.seconds) - Number<Words>(c.seconds);
    const Number<Words> scaledRadius =
        (Number<Words>(radius.first) + Number<Words>(radius.second)) * da * dc;
    const Number<Words> radiusSquared = scaledRadius * scaledRadius;
    const auto first = scaledRelative(a, b, c, d, da, dc, begin);
    const auto last = scaledRelative(a, b, c, d, da, dc, end);
    const auto velocity = difference(last, first);
    if (dot(first, velocity).sign() >= 0)
        return (dot(first, first) - radiusSquared).sign();
    if (dot(last, velocity).sign() <= 0)
        return (dot(last, last) - radiusSquared).sign();
    const auto normal = cross(first, last);
    return (dot(normal, normal) - radiusSquared * dot(velocity, velocity)).sign();
}
using interval_detail::Interval;
using Intervals = std::array<Interval, 3>;
Intervals intervalPosition(const TimedLinearPoint& a, const TimedLinearPoint& b, double time) {
    Intervals out;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (time == a.seconds || a.position[i] == b.position[i])
            out[i] = Interval::point(a.position[i]);
        else if (time == b.seconds)
            out[i] = Interval::point(b.position[i]);
        else {
            const auto fraction = (Interval::point(time) - Interval::point(a.seconds))
                                  / (Interval::point(b.seconds) - Interval::point(a.seconds));
            out[i] = Interval::point(a.position[i]) * (Interval::point(1) - fraction)
                     + Interval::point(b.position[i]) * fraction;
        }
    }
    return out;
}
Intervals intervalDifference(const Intervals& a, const Intervals& b) {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
Interval intervalDot(const Intervals& a, const Intervals& b) {
    auto out = Interval::point(0);
    for (std::size_t i = 0; i < a.size(); ++i)
        out = out + a[i] * b[i];
    return out;
}
Interval intervalNorm(const Intervals& a) {
    auto out = Interval::point(0);
    for (const auto& value : a)
        out = out + value.squared();
    return out;
}
std::optional<int> filteredComparison(const TimedLinearPoint& a,
                                      const TimedLinearPoint& b,
                                      const TimedLinearPoint& c,
                                      const TimedLinearPoint& d,
                                      LinearRadiusSum radius) {
    if (!NonnegativeFloatBounds::supported())
        return std::nullopt;
    const auto radiusBounds = Interval::point(radius.first) + Interval::point(radius.second);
    // Three structural axes. A strict gap between the original complete segment
    // boxes proves separation even before temporal clipping. No epsilon and no
    // rounded projected point can create a certificate. O(1) time/local storage.
    for (std::size_t i = 0; i < a.position.size(); ++i) {
        const auto forward = Interval::point(std::min(a.position[i], b.position[i]))
                             - Interval::point(std::max(c.position[i], d.position[i]));
        const auto reverse = Interval::point(std::min(c.position[i], d.position[i]))
                             - Interval::point(std::max(a.position[i], b.position[i]));
        if ((forward.valid() && forward.low > radiusBounds.high)
            || (reverse.valid() && reverse.low > radiusBounds.high))
            return 1;
    }
    const auto begin = std::max(a.seconds, c.seconds), end = std::min(b.seconds, d.seconds);
    const auto first =
        intervalDifference(intervalPosition(a, b, begin), intervalPosition(c, d, begin));
    const auto last = intervalDifference(intervalPosition(a, b, end), intervalPosition(c, d, end));
    const auto delta = intervalDifference(last, first);
    const auto startDerivative = intervalDot(first, delta);
    const auto radiusSquared = radiusBounds.squared();
    if (!startDerivative.valid())
        return std::nullopt;
    if (startDerivative.low >= 0)
        return (intervalNorm(first) - radiusSquared).sign();
    if (startDerivative.high >= 0)
        return std::nullopt;
    const auto endDerivative = intervalDot(last, delta);
    if (!endDerivative.valid())
        return std::nullopt;
    if (endDerivative.high <= 0)
        return (intervalNorm(last) - radiusSquared).sign();
    if (endDerivative.low <= 0)
        return std::nullopt;
    const Intervals normal{first[1] * last[2] - first[2] * last[1],
                           first[2] * last[0] - first[0] * last[2],
                           first[0] * last[1] - first[1] * last[0]};
    return (intervalNorm(normal) - radiusSquared * intervalNorm(delta)).sign();
}
} // namespace
double LinearRadiusSum::approximate() const noexcept {
    return first + second;
}
std::optional<double> LinearRadiusSum::exactScalar() const noexcept {
    if (!finite(first) || !finite(second) || less(first, 0) || less(second, 0))
        return std::nullopt;
    constexpr auto magnitude = std::numeric_limits<std::uint64_t>::max() >> 1;
    if ((std::bit_cast<std::uint64_t>(first) & magnitude) == 0)
        return second;
    if ((std::bit_cast<std::uint64_t>(second) & magnitude) == 0)
        return first;
    if (!NonnegativeFloatBounds::supported())
        return std::nullopt;
    const double sum = approximate();
    if (!finite(sum))
        return std::nullopt;
    // FastTwoSum for sorted finite nonnegative inputs, nearest/gradual only.
    // The residual is exact; zero certifies the scalar cache/broad-phase identity.
    // O(1) operations/storage, no retained data or change to the caller's mode.
    const double large = std::max(first, second), small = std::min(first, second);
    return small - (sum - large) == 0 ? std::optional<double>{sum} : std::nullopt;
}
double LinearRadiusSum::upperBound() const noexcept {
    if (const auto exact = exactScalar())
        return *exact;
    if (!NonnegativeFloatBounds::supported() || !finite(first) || !finite(second) || less(first, 0)
        || less(second, 0))
        return std::numeric_limits<double>::infinity();
    return NormalFloatNeighbor::towardPositiveInfinity(approximate());
}
std::optional<int> compareTimedLinearSeparationExact(const TimedLinearPoint& a,
                                                     const TimedLinearPoint& b,
                                                     const TimedLinearPoint& c,
                                                     const TimedLinearPoint& d,
                                                     LinearRadiusSum radius) noexcept try {
    if (!validComparison(a, b, c, d, radius))
        return std::nullopt;
    InputExtent extent;
    for (const auto* p : {&a, &b, &c, &d}) {
        extent.inspect(p->seconds);
        for (double coordinate : p->position)
            extent.inspect(coordinate);
    }
    extent.inspect(radius.first);
    extent.inspect(radius.second);
    if (12 * (extent.high - extent.low) + 20 <= static_cast<int>((localWords - 1) * 32))
        return exactComparison<localWords>(a, b, c, d, radius);
    return exactComparison<dyadic_detail::wordCapacity>(a, b, c, d, radius);
} catch (const dyadic_detail::UnsupportedArithmetic&) {
    return std::nullopt;
}
std::optional<int> compareTimedLinearSeparation(const TimedLinearPoint& a,
                                                const TimedLinearPoint& b,
                                                const TimedLinearPoint& c,
                                                const TimedLinearPoint& d,
                                                LinearRadiusSum radius) noexcept {
    if (!validComparison(a, b, c, d, radius))
        return std::nullopt;
    // Constant-sized interval filter. Only a proven sign returns early. Wide
    // exponents, unknown rounding/FTZ and ambiguous boundaries use the same exact
    // primitive-input DAG. No callbacks, allocations, tolerance or host state.
    if (const auto result = filteredComparison(a, b, c, d, radius))
        return result;
    return compareTimedLinearSeparationExact(a, b, c, d, radius);
}
} // namespace rgn::framework_detail
