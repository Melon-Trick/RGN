#pragma once
#include <rgn/framework/math/detail/binary64_interval.h>

#include <array>
#include <bit>
#include <cerrno>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

#if defined(__SSE__) || defined(_M_X64)
    #include <xmmintrin.h>
#endif

namespace framework_test::binary64_interval {
using rgn::framework_detail::interval_detail::Interval;
struct Environment {
    std::fenv_t saved{};
    int error{errno};
    Environment() {
        if (std::fegetenv(&saved))
            throw std::runtime_error("cannot capture interval floating environment");
    }
    Environment(const Environment&) = delete;
    Environment& operator=(const Environment&) = delete;
    Environment(Environment&&) = delete;
    Environment& operator=(Environment&&) = delete;
    ~Environment() {
        std::fesetenv(&saved);
        errno = error;
    }
};
struct Observation {
    std::uint64_t low{}, high{};
    int flags{}, error{}, rounding{};
    bool operator==(const Observation&) const = default;
};
inline Interval reference(double low, double high) {
    if (std::isnan(low) || std::isnan(high))
        return {};
    // Host-library oracle, independent of the production adjacent-value helper.
    return {std::nextafter(low, -std::numeric_limits<double>::infinity()),
            std::nextafter(high, std::numeric_limits<double>::infinity())};
}
using Encloser = Interval (*)(double, double);
inline Observation observe(int initialFlags, Encloser operation, double low, double high) {
    std::feclearexcept(FE_ALL_EXCEPT);
    if (initialFlags)
        std::feraiseexcept(initialFlags);
    errno = E2BIG;
    // An opaque call prevents cross-observation CSE of the signaling-NaN test.
    // Otherwise identical old/new inline bodies can spuriously reuse the first
    // isnan result after feclearexcept and suppress the second FE_INVALID.
    Encloser volatile dispatch = operation;
    const auto result = dispatch(low, high);
    return {std::bit_cast<std::uint64_t>(result.low),
            std::bit_cast<std::uint64_t>(result.high),
            std::fetestexcept(FE_ALL_EXCEPT),
            errno,
            std::fegetround()};
}
inline void equivalent(double low, double high, int flags) {
    const int rounding = std::fegetround();
    const auto expected = observe(flags, reference, low, high);
    const auto actual = observe(flags, Interval::enclose, low, high);
    if (expected != actual || actual.rounding != rounding) {
        std::cerr << "interval inputs=" << std::bit_cast<std::uint64_t>(low) << ','
                  << std::bit_cast<std::uint64_t>(high) << " rounding=" << rounding
                  << " expected=" << expected.low << ',' << expected.high << ',' << expected.flags
                  << ',' << expected.error << " actual=" << actual.low << ',' << actual.high << ','
                  << actual.flags << ',' << actual.error << '\n';
        throw std::runtime_error("interval changed endpoint bits, flags, errno or rounding");
    }
}
inline std::size_t campaign() {
    using Limits = std::numeric_limits<double>;
    const auto infinity = Limits::infinity();
    const std::array boundaries{0.,
                                -0.,
                                Limits::denorm_min(),
                                -Limits::denorm_min(),
                                Limits::min(),
                                -Limits::min(),
                                std::nextafter(Limits::min(), 0.),
                                -std::nextafter(Limits::min(), 0.),
                                std::nextafter(Limits::min(), infinity),
                                -std::nextafter(Limits::min(), infinity),
                                1.,
                                -1.,
                                Limits::max(),
                                -Limits::max(),
                                infinity,
                                -infinity,
                                Limits::quiet_NaN(),
                                -Limits::quiet_NaN(),
                                Limits::signaling_NaN(),
                                -Limits::signaling_NaN()};
    std::size_t count{};
    for (int rounding : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        if (std::fesetround(rounding))
            continue;
        for (double low : boundaries)
            for (double high : boundaries) {
                equivalent(low, high, FE_DIVBYZERO);
                ++count;
            }
        std::uint64_t state = 179254769;
        const auto scalar = [&state] {
            state = state * 6364136223846793005ULL + 1442695040888963407ULL;
            return std::bit_cast<double>(state);
        };
        for (std::size_t i = 0; i < 65536; ++i) {
            const double low = scalar(), high = scalar();
            equivalent(low, high, 0);
            ++count;
        }
    }
    return count;
}
inline void verify() {
    const Environment restore;
    auto count = campaign();
#if defined(__SSE__) || defined(_M_X64)
    const auto original = _mm_getcsr();
    constexpr unsigned flushToZero = 1U << 15U, denormalsAreZero = 1U << 6U;
    for (unsigned mode : {flushToZero, denormalsAreZero, flushToZero | denormalsAreZero}) {
        _mm_setcsr(original | mode);
        count += campaign();
    }
    _mm_setcsr(original);
#endif
    std::cout << "binary64_interval_enclosures=" << count << '\n';
}
} // namespace framework_test::binary64_interval
