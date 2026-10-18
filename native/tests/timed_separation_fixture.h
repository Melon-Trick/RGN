#pragma once

#include <rgn/framework/math/nonnegative_float_bounds.h>
#include <rgn/framework/math/timed_linear_separation.h>

#include <array>
#include <cfenv>
#include <cmath>
#include <limits>
#include <stdexcept>

#if defined(__SSE__) || defined(_M_X64)
    #include <xmmintrin.h>
#endif

namespace framework_test::timed_separation {
using rgn::framework_detail::TimedLinearPoint;

inline void check(const TimedLinearPoint& a,
                  const TimedLinearPoint& b,
                  const TimedLinearPoint& c,
                  const TimedLinearPoint& d,
                  rgn::framework_detail::LinearRadiusSum radius,
                  int wanted) {
    const auto exact = rgn::framework_detail::compareTimedLinearSeparationExact(a, b, c, d, radius);
    const auto filtered = rgn::framework_detail::compareTimedLinearSeparation(a, b, c, d, radius);
    if (!exact || *exact != wanted || exact != filtered)
        throw std::runtime_error("exact/filtered primitive separation verdict");
    const auto reversed = rgn::framework_detail::compareTimedLinearSeparation(c, d, a, b, radius);
    if (reversed != exact)
        throw std::runtime_error("primitive separation pair symmetry");
}

inline void contacts() {
    const double dt = static_cast<double>(1.F / 60.F);
    const TimedLinearPoint a{{-7, 0, 0}, 0}, b{{14, 0, 0}, 3 * dt};
    for (double radius : {.3, 1.e-8, 1.e-15}) {
        const TimedLinearPoint c{{0, radius, 0}, 0}, d{{0, radius, 0}, dt};
        check(a, b, c, d, radius, 0);
        check(a, b, c, d, radius * 2, -1);
        check(a, b, c, d, radius / 2, 1);
    }
    // Interior projection, first and last endpoint minima, and parallel motion.
    check({{-1, 0, 0}, 0}, {{1, 0, 0}, 1}, {{0, 1, 0}, 0}, {{0, 1, 0}, 1}, 1, 0);
    check({{1, 0, 0}, 0}, {{2, 0, 0}, 1}, {{0, 0, 0}, 0}, {{0, 0, 0}, 1}, 1, 0);
    check({{2, 0, 0}, 0}, {{1, 0, 0}, 1}, {{0, 0, 0}, 0}, {{0, 0, 0}, 1}, 1, 0);
    check({{0, 0, 0}, 0}, {{1, 0, 0}, 1}, {{0, 1, 0}, 0}, {{1, 1, 0}, 1}, 1, 0);
    check({{0, 0, 0}, 0}, {{1, 0, 0}, 1}, {{0, 1, 0}, 0}, {{1, 1, 0}, 1}, .5, 1);
}

inline void radiusComponents() {
    using rgn::framework_detail::LinearRadiusSum;
    for (double tiny : {0x1p-30, 0x1p-60, 0x1p-100}) {
        for (double factor : {0., 1., 2.}) {
            check({{1, 0, 0}, 0},
                  {{1, 0, 0}, 1},
                  {{-factor * tiny, 0, 0}, 0},
                  {{-factor * tiny, 0, 0}, 1},
                  LinearRadiusSum{1, tiny},
                  factor < 1    ? -1
                  : factor == 1 ? 0
                                : 1);
        }
    }
    const LinearRadiusSum mixed{1, 0x1p-60};
    const auto scalar = LinearRadiusSum{.5, .5}.exactScalar();
    if (mixed.exactScalar() || !(mixed.upperBound() > 1) || (scalar && *scalar != 1)
        || (rgn::framework_detail::NonnegativeFloatBounds::supported() && !scalar))
        throw std::runtime_error("radius sum scalar/broad bound certificate");
    const double huge = std::numeric_limits<double>::max();
    check({{huge, 0, 0}, 0},
          {{huge, 0, 0}, 1},
          {{-huge, 0, 0}, 0},
          {{-huge, 0, 0}, 1},
          LinearRadiusSum{huge, huge},
          0);
}

inline void extremeLattices() {
    const double tiny = std::numeric_limits<double>::denorm_min();
    const double huge = std::numeric_limits<double>::max();
    check({{huge, 0, 0}, 0},
          {{huge, 0, 0}, tiny},
          {{-tiny, 0, 0}, 0},
          {{-tiny, 0, 0}, tiny},
          rgn::framework_detail::LinearRadiusSum{huge, tiny},
          0);
    check({{0, 0, 0}, 0}, {{0, 0, 0}, tiny}, {{tiny, 0, 0}, 0}, {{tiny, 0, 0}, tiny}, tiny, 0);
    check({{0, 0, 0}, 0}, {{0, 0, 0}, tiny}, {{tiny, 0, 0}, 0}, {{tiny, 0, 0}, tiny}, 0, 1);
    check({{-huge, 0, 0}, -huge},
          {{huge, 0, 0}, huge},
          {{0, tiny, 0}, -tiny},
          {{0, tiny, 0}, tiny},
          tiny,
          0);
    check({{-huge, 0, 0}, -huge},
          {{huge, 0, 0}, huge},
          {{0, tiny, 0}, -tiny},
          {{0, tiny, 0}, tiny},
          0,
          1);
}

struct RoundingScope {
    int saved{std::fegetround()};
    RoundingScope() = default;
    RoundingScope(const RoundingScope&) = delete;
    RoundingScope& operator=(const RoundingScope&) = delete;
    RoundingScope(RoundingScope&&) = delete;
    RoundingScope& operator=(RoundingScope&&) = delete;
    ~RoundingScope() {
        std::fesetround(saved);
    }
};

inline void environments() {
    RoundingScope restore;
    for (int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(mode) != 0)
            continue;
        extremeLattices();
        if (std::fegetround() != mode)
            throw std::runtime_error("separation changed caller rounding mode");
    }
    std::fesetround(FE_TONEAREST);
#if defined(__SSE__) || defined(_M_X64)
    struct SubnormalScope {
        unsigned saved{_mm_getcsr()};
        SubnormalScope() = default;
        SubnormalScope(const SubnormalScope&) = delete;
        SubnormalScope& operator=(const SubnormalScope&) = delete;
        SubnormalScope(SubnormalScope&&) = delete;
        SubnormalScope& operator=(SubnormalScope&&) = delete;
        ~SubnormalScope() {
            _mm_setcsr(saved);
        }
    } subnormalRestore;
    constexpr unsigned flushToZero = 1U << 15U, denormalsAreZero = 1U << 6U;
    for (unsigned mode : {flushToZero, denormalsAreZero, flushToZero | denormalsAreZero}) {
        _mm_setcsr(subnormalRestore.saved | mode);
        // Some hosts/emulators mask unsupported control bits when written.
        // Compare the actual admitted environment before/after the predicate.
        const unsigned admitted = _mm_getcsr();
        extremeLattices();
        if ((_mm_getcsr() & (flushToZero | denormalsAreZero))
            != (admitted & (flushToZero | denormalsAreZero)))
            throw std::runtime_error("separation changed caller subnormal mode");
    }
#endif
}

inline void invalid() {
    using rgn::framework_detail::compareTimedLinearSeparation;
    const TimedLinearPoint a{{0, 0, 0}, 0}, b{{1, 0, 0}, 1};
    for (double radius :
         {-1., std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
        if (compareTimedLinearSeparation(a, b, a, b, radius))
            throw std::runtime_error("invalid radius accepted");
    if (compareTimedLinearSeparation(a, a, a, b, 1)
        || compareTimedLinearSeparation(a, b, b, {{2, 0, 0}, 2}, 1)
        || compareTimedLinearSeparation(
            {{std::numeric_limits<double>::infinity(), 0, 0}, 0}, b, a, b, 1))
        throw std::runtime_error("invalid primitive or empty overlap accepted");
}

inline void verify() {
    contacts();
    radiusComponents();
    extremeLattices();
    environments();
    invalid();
}
} // namespace framework_test::timed_separation
