#include <rgn/framework/math/normal_float_neighbor.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/reservation_spatial_bounds.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cerrno>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace rgn;
using namespace rgn::coordination_detail;
namespace {
// Independent retained formula, including the two outward steps for zero terms.
// Compare binary results and floating status, rather than only rejection decisions.
double originalSquaredGap(Aabb a, Aabb b) {
    const auto gap = [](float low, float high, float otherLow, float otherHigh) {
        return std::max(
            0.,
            std::nextafter(
                std::max(double(low) - double(otherHigh), double(otherLow) - double(high)), 0.));
    };
    double result = 0;
    for (double value : {gap(a.min.x, a.max.x, b.min.x, b.max.x),
                         gap(a.min.y, a.max.y, b.min.y, b.max.y),
                         gap(a.min.z, a.max.z, b.min.z, b.max.z)})
        result = std::nextafter(result + std::nextafter(value * value, 0.), 0.);
    return result;
}
struct FloatingEnvironment {
    std::fenv_t saved{};
    int savedError{errno};
    FloatingEnvironment() {
        if (std::fegetenv(&saved))
            throw std::runtime_error("cannot capture floating environment");
    }
    // This stack scope exclusively restores the saved environment and errno.
    FloatingEnvironment(const FloatingEnvironment&) = delete;
    FloatingEnvironment& operator=(const FloatingEnvironment&) = delete;
    FloatingEnvironment(FloatingEnvironment&&) = delete;
    FloatingEnvironment& operator=(FloatingEnvironment&&) = delete;
    ~FloatingEnvironment() {
        std::fesetenv(&saved);
        errno = savedError;
    }
};
void identicalGap(Aabb a, Aabb b) {
    std::feclearexcept(FE_ALL_EXCEPT);
    const auto expected = std::bit_cast<std::uint64_t>(originalSquaredGap(a, b));
    const auto flags = std::fetestexcept(FE_ALL_EXCEPT);
    std::feclearexcept(FE_ALL_EXCEPT);
    const auto actual = std::bit_cast<std::uint64_t>(ReservationSpatialBounds::squaredGap(a, b));
    const auto actualFlags = std::fetestexcept(FE_ALL_EXCEPT);
    if (actual != expected || actualFlags != flags) {
        std::cerr << "rounding=" << std::fegetround() << " expected_bits=" << expected
                  << " actual_bits=" << actual << " expected_flags=" << flags
                  << " actual_flags=" << actualFlags << '\n';
        for (float v : {a.min.x,
                        a.min.y,
                        a.min.z,
                        a.max.x,
                        a.max.y,
                        a.max.z,
                        b.min.x,
                        b.min.y,
                        b.min.z,
                        b.max.x,
                        b.max.y,
                        b.max.z})
            std::cerr << std::bit_cast<std::uint32_t>(v) << ' ';
        std::cerr << '\n';
        throw std::runtime_error("squared gap changed binary value or floating status");
    }
}
std::size_t gapRounding() {
    const FloatingEnvironment environment;
    std::size_t count{};
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(mode))
            throw std::runtime_error("cannot select floating rounding mode");
        // Zero axes must retain the downward steps after a positive term.
        for (unsigned axes = 0; axes < 8; ++axes) {
            const Vec3 p{axes & 1 ? 1.F : 0.F, axes & 2 ? 1.F : 0.F, axes & 4 ? 1.F : 0.F};
            identicalGap({{}, {}}, {p, p});
            identicalGap({{-1, -1, -1}, {1, 1, 1}}, {{-0.F, -0.F, -0.F}, {0, 0, 0}});
            count += 2;
        }
        for (float value : {std::numeric_limits<float>::denorm_min(),
                            std::numeric_limits<float>::min(),
                            std::numeric_limits<float>::max(),
                            std::numeric_limits<float>::infinity(),
                            std::numeric_limits<float>::quiet_NaN(),
                            std::numeric_limits<float>::signaling_NaN()}) {
            identicalGap({{-value, -value, -value}, {value, value, value}}, {{}, {}});
            identicalGap({{value, 0, 0}, {value, 0, 0}}, {{value, 0, 0}, {value, 0, 0}});
            count += 2;
        }
        std::uint32_t state = 139729U;
        const auto scalar = [&] {
            state = state * 1664525U + 1013904223U;
            // All finite binary32 exponents, signs and significands, including zeros.
            const auto bits = (state & 0x7f800000U) == 0x7f800000U ? state ^ 0x00800000U : state;
            return std::bit_cast<float>(bits);
        };
        for (unsigned i = 0; i < 25000; ++i) {
            const auto point = [&] { return Vec3{scalar(), scalar(), scalar()}; };
            const auto a = ReservationSpatialBounds::box(point(), point());
            const auto b = ReservationSpatialBounds::box(point(), point());
            identicalGap(a, b);
            identicalGap(b, a);
            count += 2;
        }
    }
    return count;
}
std::size_t normalSteps() {
    const FloatingEnvironment environment;
    std::size_t count{};
    const auto check = [&](std::uint64_t bits, bool increasing) {
        volatile double value = std::bit_cast<double>(bits);
        std::feclearexcept(FE_ALL_EXCEPT);
        errno = 0;
        const auto expected = std::bit_cast<std::uint64_t>(
            std::nextafter(value, increasing ? std::numeric_limits<double>::infinity() : 0.));
        const auto flags = std::fetestexcept(FE_ALL_EXCEPT), error = errno;
        std::feclearexcept(FE_ALL_EXCEPT);
        errno = 0;
        const auto actual = std::bit_cast<std::uint64_t>(
            increasing
                ? framework_detail::NormalFloatNeighbor::towardPositiveInfinity(double(value))
                : framework_detail::NormalFloatNeighbor::towardZero(double(value)));
        if (actual != expected || std::fetestexcept(FE_ALL_EXCEPT) != flags || errno != error)
            throw std::runtime_error("normal step changed bits, floating status or errno");
        ++count;
    };
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(mode))
            throw std::runtime_error("cannot select normal-step rounding mode");
        for (double value : {0.,
                             -0.,
                             std::numeric_limits<double>::denorm_min(),
                             std::numeric_limits<double>::min(),
                             std::numeric_limits<double>::max(),
                             std::numeric_limits<double>::infinity(),
                             std::numeric_limits<double>::quiet_NaN(),
                             std::numeric_limits<double>::signaling_NaN(),
                             1.}) {
            const auto bits = std::bit_cast<std::uint64_t>(value);
            // Neighbors include both normal/subnormal transitions and NaN payloads.
            for (auto candidate : {bits - 1, bits, bits + 1}) {
                for (bool increasing : {false, true}) {
                    check(candidate, increasing);
                    check(candidate ^ (std::uint64_t{1} << 63), increasing);
                }
            }
        }
        std::uint64_t state = 139729U;
        for (unsigned i = 0; i < 100000; ++i) {
            state = state * 6364136223846793005ULL + 1442695040888963407ULL;
            check(state, false);
            check(state, true);
        }
    }
    return count;
}
using Vector = std::array<long double, 3>;
Vector difference(Vec3 a, Vec3 b) {
    return {static_cast<long double>(a.x) - b.x,
            static_cast<long double>(a.y) - b.y,
            static_cast<long double>(a.z) - b.z};
}
long double dot(Vector a, Vector b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
// Independent closest-segment oracle: stationary quadratic candidate and all
// four boundary minimizers, in long double. Small integer/power-of-two inputs.
long double closest(Vec3 a0, Vec3 a1, Vec3 b0, Vec3 b1) {
    const auto r = difference(a0, b0), u = difference(a1, a0), v = difference(b1, b0);
    const auto aa = dot(u, u), bb = dot(u, v), cc = dot(v, v), d = dot(r, u), e = dot(r, v);
    long double best = std::numeric_limits<long double>::infinity();
    const auto candidate = [&](long double s, long double t) {
        Vector delta{};
        for (unsigned i = 0; i < 3; ++i)
            delta[i] = r[i] + s * u[i] - t * v[i];
        best = std::min(best, dot(delta, delta));
    };
    for (long double s : {0.L, 1.L})
        candidate(s, cc > 0 ? std::clamp((e + s * bb) / cc, 0.L, 1.L) : 0.L);
    for (long double t : {0.L, 1.L})
        candidate(aa > 0 ? std::clamp((t * bb - d) / aa, 0.L, 1.L) : 0.L, t);
    const auto determinant = aa * cc - bb * bb;
    if (determinant > 0) {
        const auto s = (bb * e - cc * d) / determinant, t = (aa * e - bb * d) / determinant;
        if (s >= 0 && s <= 1 && t >= 0 && t <= 1)
            candidate(s, t);
    }
    return best;
}

struct Results {
    std::size_t cases{};
};
void oneModel(Vec3 a0, Vec3 a1, Vec3 b0, Vec3 b1, double radius, Results& result) {
    const auto a = ReservationSpatialBounds::segment(a0, a1),
               b = ReservationSpatialBounds::segment(b0, b1);
    const bool next = ReservationSpatialBounds::disjoint(a, b, radius);
    const auto optimum = closest(a0, a1, b0, b1),
               squared = static_cast<long double>(radius) * radius;
    if (next && optimum <= squared)
        throw std::runtime_error("joint projection rejected intersecting segment capsules");
    ++result.cases;
}
Results segmentModels() {
    std::uint32_t state = 139729U;
    const auto scalar = [&] {
        state = state * 1664525U + 1013904223U;
        return static_cast<float>(int(state % 33) - 16);
    };
    Results result;
    for (float scale : {.125F, 1.F, 8.F})
        for (unsigned i = 0; i < 50000; ++i) {
            const auto point = [&] {
                return Vec3{scale * scalar(), scale * scalar(), scale * scalar()};
            };
            const auto a0 = point(), a1 = point(), b0 = point(), b1 = point();
            oneModel(a0, a1, b0, b1, double(scale) * double(1 + i % 32) / 4., result);
        }
    return result;
}
void boundary(int x, int y, int z) {
    const auto p = Vec3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
    const double norm = std::sqrt(double(x * x + y * y + z * z));
    double radius = norm;
    for (unsigned n = 0; n < 4; ++n)
        radius = std::nextafter(radius, std::numeric_limits<double>::infinity());
    const auto a = ReservationSpatialBounds::segment({}, {}),
               b = ReservationSpatialBounds::segment(p, p);
    if (ReservationSpatialBounds::disjoint(a, b, radius))
        throw std::runtime_error("outward contact radius incorrectly rejected");
    const long long pos = static_cast<long long>(x + y) * (x + y)
                          + static_cast<long long>(y + z) * (y + z)
                          + static_cast<long long>(z + x) * (z + x);
    const long long neg = static_cast<long long>(x - y) * (x - y)
                          + static_cast<long long>(y - z) * (y - z)
                          + static_cast<long long>(z - x) * (z - x);
    if (pos + neg != 4LL * (x * x + y * y + z * z))
        throw std::runtime_error("six-projection identity failed exact integer check");
}
std::size_t boundaries() {
    std::size_t count{};
    for (int x = -16; x <= 16; ++x)
        for (int y = -16; y <= 16; ++y)
            for (int z = -16; z <= 16; ++z) {
                boundary(x, y, z);
                ++count;
            }
    return count;
}
std::size_t extremes() {
    std::size_t count{};
    for (float scale : {std::numeric_limits<float>::denorm_min() * 16.F,
                        1e-30F,
                        1e30F,
                        std::numeric_limits<float>::max() / 8.F}) {
        const auto point = Vec3{scale, scale, scale};
        const auto a = ReservationSpatialBounds::segment({}, {}),
                   b = ReservationSpatialBounds::segment(point, point);
        double radius = std::sqrt(3.) * double(scale);
        for (unsigned n = 0; n < 4; ++n)
            radius = std::nextafter(radius, std::numeric_limits<double>::infinity());
        if (ReservationSpatialBounds::disjoint(a, b, radius)
            || !ReservationSpatialBounds::disjoint(a, b, double(scale) / 2.))
            throw std::runtime_error("extreme float capsule separation changed");
        const auto crossingA = ReservationSpatialBounds::segment({-scale, 0, 0}, {scale, 0, 0});
        const auto crossingB = ReservationSpatialBounds::segment({0, -scale, 0}, {0, scale, 0});
        if (ReservationSpatialBounds::disjoint(crossingA, crossingB, 0.))
            throw std::runtime_error("extreme float crossing was discarded");
        count += 3;
    }
    return count;
}
Vec3 transformed(Vec3 point, float scale, unsigned rotation, float translation) {
    point = {point.x * scale + translation,
             point.y * scale + translation,
             point.z * scale + translation};
    for (unsigned i = 0; i < rotation; ++i)
        point = {point.y, point.z, point.x};
    return point;
}
void jointCase(float scale, unsigned rotation, float translation) {
    const auto a0 = transformed({-1, -1, 2}, scale, rotation, translation);
    const auto a1 = transformed({-1.625F, .75F, .75F}, scale, rotation, translation);
    const auto b0 = transformed({-.875F, 1, .375F}, scale, rotation, translation);
    const auto b1 = transformed({0, 1.625F, -1.125F}, scale, rotation, translation);
    const double radius = double(scale) * .8125;
    const auto a = ReservationSpatialBounds::segment(a0, a1),
               b = ReservationSpatialBounds::segment(b0, b1);
    if (closest(a0, a1, b0, b1) <= static_cast<long double>(radius) * radius
        || !ReservationSpatialBounds::disjoint(a, b, radius))
        throw std::runtime_error("joint six-projection regression was not certified");
}
std::size_t jointRegression() {
    std::size_t count{};
    for (float scale : {.125F, 1.F, 8.F})
        for (unsigned rotation = 0; rotation < 3; ++rotation)
            for (float translation : {0.F, 17.F}) {
                jointCase(scale, rotation, translation);
                ++count;
            }
    return count;
}
} // namespace
int main() {
    try {
        const auto roundingCount = gapRounding();
        const auto normalCount = normalSteps();
        const auto regressions = jointRegression();
        const auto result = segmentModels();
        const auto count = boundaries();
        const auto extremeCount = extremes();
        if (sizeof(ReservationSpatialBounds) != 72)
            throw std::runtime_error("additional proofs or payload changed");
        std::cout << "binary_and_fenv_gaps=" << roundingCount << " normal_steps=" << normalCount
                  << " closest_segment_models=" << result.cases
                  << " joint_regressions=" << regressions
                  << " integer_identity_and_contacts=" << count
                  << " extreme_float_checks=" << extremeCount << " payload_bytes=72\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
