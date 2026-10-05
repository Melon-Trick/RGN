#pragma once
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
namespace rgn::framework_detail {
// Value accumulator over admitted finite binary64 inputs. Records the common
// dyadic lattice and absolute extent without allocation, rounding or callbacks.
// Signed zero adds no finer lattice. Values need not be nonnegative.
class Binary64DyadicLattice {
public:
    void inspect(double value) noexcept {
        if (value == 0)
            return;
        const auto bits = std::bit_cast<std::uint64_t>(std::abs(value));
        const auto exponent = (bits >> 52U) & 2047U;
        const auto fraction = bits & ((std::uint64_t{1} << 52U) - 1);
        const auto mantissa = fraction | (exponent ? std::uint64_t{1} << 52U : 0);
        const int power = (exponent ? static_cast<int>(exponent) - 1023 - 52 : -1074)
                          + std::countr_zero(mantissa);
        exponent_ = std::min(exponent_, power);
        magnitude_ = std::max(magnitude_, std::abs(value));
    }
    int exponent() const noexcept {
        return exponent_;
    }
    double magnitude() const noexcept {
        return magnitude_;
    }

private:
    int exponent_{1024};
    double magnitude_{};
};
} // namespace rgn::framework_detail
