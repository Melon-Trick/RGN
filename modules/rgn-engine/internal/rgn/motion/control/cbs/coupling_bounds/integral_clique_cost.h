#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/framework/math/integral_clique_floor.h>
#include <rgn/motion/control/cbs/coupling_bounds/integral_clique_contract.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
namespace rgn::coordination_detail {
// Uniform minimum of all certified pair gains on the clique. This is a lower
// bound of weighted integer cover; it is NOT an exact weighted-cover solver.
// Integer minimum: even w=2m -> n*m; odd w=2m+1 -> n*m+n-1. A smallest x<=m
// forces every other x>=w-x. If all x>m their sum is larger. The constructed
// assignments (all m), or (one m, all others m+1), attain these minima.
class CbsIntegralCliqueCostGain {
public:
    explicit CbsIntegralCliqueCostGain(framework_detail::ExactDyadicSumCertificate proof)
        : proof_(proof) {}
    std::optional<double> operator()(CbsIntegralCliqueInputs inputs) const noexcept {
        const auto count = inputs.unary.size();
        constexpr auto maximum = std::numeric_limits<std::size_t>::max();
        if (count < 2 || count > maximum / (count - 1)
            || inputs.pairLower.size() != count * (count - 1) / 2)
            return std::nullopt;
        std::uint64_t minimum = std::numeric_limits<std::uint64_t>::max();
        std::size_t edge{};
        for (std::size_t a = 0; a < count; ++a) {
            const auto first = proof_.integerUnits(inputs.unary[a]);
            if (!first)
                return std::nullopt;
            for (std::size_t b = a + 1; b < count; ++b) {
                const auto second = proof_.integerUnits(inputs.unary[b]);
                const auto lower = proof_.integerUnits(inputs.pairLower[edge++]);
                if (!second || !lower)
                    return std::nullopt;
                // Every admitted scalar is below 2^53; the two-term base fits uint64.
                const auto current = *first + *second;
                minimum = std::min(minimum, *lower > current ? *lower - current : 0);
            }
        }
        const auto floor = framework_detail::integralCliqueFloor(count, minimum);
        return floor ? proof_.valueForUnits(*floor) : std::nullopt;
    }

private:
    framework_detail::ExactDyadicSumCertificate proof_;
};
static_assert(CbsIntegralCliqueGain<CbsIntegralCliqueCostGain>);
} // namespace rgn::coordination_detail
