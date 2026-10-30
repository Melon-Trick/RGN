#pragma once
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
namespace rgn::framework_detail {
// Technical value contract, nonnegative binary64 bounds. No allocation,
// callbacks, navigation, rounding-mode mutation or retained state. Read current
// thread's rounding and subnormal arithmetic at admission: IEEE binary64/nearest
// required, no fast-math/FTZ. Arithmetic may raise floating status flags.
// Adjacent outward values conservatively enclose each operation, including
// subnormals. down clamps a negative outward zero to zero, up may be infinity.
struct NonnegativeFloatBounds {
    template <class Real>
    static bool gradualSubnormals() noexcept {
        if constexpr (sizeof(Real) != sizeof(std::uint64_t))
            return false;
        else {
            volatile Real tiny = std::numeric_limits<Real>::denorm_min(), one = 1;
            return std::bit_cast<std::uint64_t>(tiny * one) == 1;
        }
    }
    static bool supported() noexcept {
#if defined(__FAST_MATH__)
        return false;
#else
        if (!std::numeric_limits<double>::is_iec559 || std::numeric_limits<double>::radix != 2
            || std::numeric_limits<double>::digits != 53 || std::fegetround() != FE_TONEAREST)
            return false;
        return gradualSubnormals<double>();
#endif
    }
    static bool valid(double x) noexcept {
        return std::isfinite(x) && x >= 0;
    }
    static double down(double x) noexcept {
        const auto value = std::nextafter(x, -std::numeric_limits<double>::infinity());
        return value > 0 ? value : 0;
    }
    static double up(double x) noexcept {
        return std::nextafter(x, std::numeric_limits<double>::infinity());
    }
    static double addDown(double a, double b) noexcept {
        return down(a + b);
    }
    static double addUp(double a, double b) noexcept {
        return up(a + b);
    }
    static double subtractDown(double a, double b) noexcept {
        return down(a - b);
    }
    static std::optional<double> sumRelativeError(std::size_t terms) noexcept {
        if (!supported() || terms == 0)
            return std::nullopt;
        if (terms == 1)
            return 0;
        const double n = up(static_cast<double>(terms - 1));
        const double nu = up(n * (std::numeric_limits<double>::epsilon() * .5));
        if (nu >= .5)
            return std::nullopt;
        const double denominator = subtractDown(1, nu);
        const double gamma = up(nu / denominator);
        if (!valid(gamma) || gamma >= 1)
            return std::nullopt;
        return gamma;
    }
};
} // namespace rgn::framework_detail
