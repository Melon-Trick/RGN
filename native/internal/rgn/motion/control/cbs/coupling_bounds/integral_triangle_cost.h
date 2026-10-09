#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/integral_triangle_contract.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
namespace rgn::coordination_detail {
class CbsIntegralTriangleCostGain {
public:
    explicit CbsIntegralTriangleCostGain(framework_detail::ExactDyadicSumCertificate proof)
        : proof_(proof) {}
    std::optional<double> operator()(CbsIntegralTriangleInputs inputs) const noexcept {
        constexpr std::array<std::array<std::size_t, 2>, 3> pairs{{{{0, 1}}, {{1, 2}}, {{0, 2}}}};
        std::array<std::uint64_t, 3> unary{}, lower{}, gains{};
        for (std::size_t i = 0; i < 3; ++i) {
            const auto u = proof_.integerUnits(inputs.unary[i]),
                       l = proof_.integerUnits(inputs.pairLower[i]);
            if (!u || !l)
                return std::nullopt;
            unary[i] = *u;
            lower[i] = *l;
        }
        for (std::size_t i = 0; i < 3; ++i) {
            const auto base = unary[pairs[i][0]] + unary[pairs[i][1]];
            gains[i] = lower[i] > base ? lower[i] - base : 0;
        }
        // Each gain <2^53; three of them fit uint64. Every feasible improvement is
        // an integer lattice index, so ceil(half-sum) is an admissible integral floor.
        const auto half = (gains[0] + gains[1] + gains[2] + 1) / 2;
        return proof_.valueForUnits(std::max(*std::max_element(gains.begin(), gains.end()), half));
    }

private:
    framework_detail::ExactDyadicSumCertificate proof_;
};
static_assert(CbsIntegralTriangleGain<CbsIntegralTriangleCostGain>);
} // namespace rgn::coordination_detail
