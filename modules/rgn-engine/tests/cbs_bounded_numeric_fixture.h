#pragma once
#include <rgn/motion/control/cbs/search/factor_bound.h>

#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
namespace cbs_test::bounded_numeric {
class ScopedRounding final {
public:
    explicit ScopedRounding(int mode) : previous_(std::fegetround()) {
        if (previous_ == -1 || std::fesetround(mode) != 0)
            throw std::runtime_error("rounding mode is unavailable");
    }
    ~ScopedRounding() {
        std::fesetround(previous_);
    }
    ScopedRounding(const ScopedRounding&) = delete;
    ScopedRounding& operator=(const ScopedRounding&) = delete;
    ScopedRounding(ScopedRounding&&) = delete;
    ScopedRounding& operator=(ScopedRounding&&) = delete;

private:
    int previous_;
};
inline void verifyUnsupportedRounding() {
    for (int mode : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        const ScopedRounding rounding(mode);
        bool refused = false;
        try {
            const rgn::coordination_detail::CbsFocalFactorBound bound(1.25);
        } catch (const rgn::query_detail::QueryFailure& failure) {
            refused = failure.status == rgn::PathStatus::invalidRequest;
        }
        if (!refused || std::fegetround() != mode)
            throw std::runtime_error("bounded admission accepted or changed unsupported rounding");
    }
    if (!rgn::framework_detail::NonnegativeFloatBounds::supported())
        throw std::runtime_error("rounding mode was not restored");
}
inline double finite(std::uint64_t& state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    auto bits = state & 0x7fffffffffffffffULL;
    if ((bits & 0x7ff0000000000000ULL) == 0x7ff0000000000000ULL)
        bits &= ~0x0010000000000000ULL;
    return std::bit_cast<double>(bits);
}
inline double factor(std::size_t index, std::uint64_t& state) {
    const double choices[]{
        1., std::nextafter(1., 2.), 1.01, 1.25, 2., std::numeric_limits<double>::max()};
    if (index % 8 < 6)
        return choices[index % 8];
    return std::max(1., finite(state));
}
inline void verify(bool emit = false) {
    verifyUnsupportedRounding();
    std::uint64_t state = 0x51f015fea56dab13ULL;
    for (std::size_t i = 0; i < 16384; ++i) {
        const double minimum = finite(state), multiplier = factor(i, state);
        const double ceiling = rgn::coordination_detail::CbsFocalFactorBound(multiplier)(minimum);
        if (!std::isfinite(ceiling) || ceiling < minimum
            || (multiplier == 1. && ceiling != minimum))
            throw std::runtime_error("runtime factor ceiling lost finite minimum or factor one");
        if (emit)
            std::cout << "BOUNDED_NUMERIC " << std::hexfloat << minimum << ' ' << multiplier << ' '
                      << ceiling << std::defaultfloat << '\n';
    }
    for (double minimum : {0.,
                           std::numeric_limits<double>::denorm_min(),
                           std::numeric_limits<double>::min(),
                           1.,
                           std::numeric_limits<double>::max()})
        for (double multiplier :
             {1., std::nextafter(1., 2.), 1.01, 1.25, 2., std::numeric_limits<double>::max()}) {
            const auto ceiling = rgn::coordination_detail::CbsFocalFactorBound(multiplier)(minimum);
            if (!std::isfinite(ceiling) || ceiling < minimum)
                throw std::runtime_error("extreme runtime ceiling lost finite minimum");
            if (emit)
                std::cout << "BOUNDED_NUMERIC " << std::hexfloat << minimum << ' ' << multiplier
                          << ' ' << ceiling << std::defaultfloat << '\n';
        }
}
} // namespace cbs_test::bounded_numeric
