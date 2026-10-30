#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::framework_detail {
// Value proof for finite signed inputs on one binary64 lattice 2^exponent.
// The caller has inspected EVERY timestamp, including clock and quantum, and
// supplies their maximum absolute value. For admitted ticks <= maximum, each
// displaced difference has magnitude <= 2*magnitude + maximum*quantum. The checked
// integer bound proves products, differences and nonnegative sums exact in any
// order, including disjoint replacements of their terms. No data/host is retained.
// Unknown rounding/subnormal capability or insufficient headroom returns absent.
class ExactDyadicSumCertificate {
public:
    static std::optional<ExactDyadicSumCertificate> admit(std::size_t count,
                                                          std::size_t maximum,
                                                          double quantum,
                                                          double magnitude,
                                                          int exponent) noexcept {
        constexpr std::uint64_t largest = (std::uint64_t{1} << 53U) - 1;
        if (!NonnegativeFloatBounds::supported() || count == 0 || count > largest
            || !NonnegativeFloatBounds::valid(magnitude) || !std::isfinite(quantum) || quantum <= 0
            || quantum > magnitude || exponent < -1074 || exponent > 1023)
            return std::nullopt;
        const auto extent = units(magnitude, exponent);
        const auto step = units(quantum, exponent);
        if (!extent || !step || *step == 0)
            return std::nullopt;
        // DBL_MAX = (2^53-1)*2^971: an exact integer mantissa alone does
        // not prevent exponent overflow on very coarse lattices.
        const auto finiteUnits = exponent > 971 ? largest >> (exponent - 971) : largest;
        const auto limit = finiteUnits / static_cast<std::uint64_t>(count);
        if (*extent > limit / 2)
            return std::nullopt;
        const auto remaining = limit - 2 * *extent;
        if (maximum > remaining / *step)
            return std::nullopt;
        return ExactDyadicSumCertificate(exponent);
    }

    std::optional<std::uint64_t> integerUnits(double value) const noexcept {
        if (!NonnegativeFloatBounds::supported() || !NonnegativeFloatBounds::valid(value))
            return std::nullopt;
        return units(value, exponent_);
    }
    std::optional<double> valueForUnits(std::uint64_t value) const noexcept {
        if (!NonnegativeFloatBounds::supported() || value >= (std::uint64_t{1} << 53U))
            return std::nullopt;
        const auto scaled = std::ldexp(static_cast<double>(value), exponent_);
        return std::isfinite(scaled) ? std::optional<double>{scaled} : std::nullopt;
    }

private:
    explicit ExactDyadicSumCertificate(int exponent) : exponent_(exponent) {}
    int exponent_;

    static std::optional<std::uint64_t> units(double value, int exponent) noexcept {
        const double scaled = std::ldexp(value, -exponent);
        if (!std::isfinite(scaled) || (scaled == 0 && value != 0) || scaled >= 0x1p53
            || std::floor(scaled) != scaled)
            return std::nullopt;
        return static_cast<std::uint64_t>(scaled);
    }
};
} // namespace rgn::framework_detail
