#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/integral_clique_cost.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

#include "cbs_integral_clique_oracle_fixture.h"
namespace cbs_test::integral_clique_cost {
using integral_clique::oracle;
using integral_clique::require;

inline void verify() {
    std::size_t cases{};
    for (int exponent : {-1074, -1022, -17, 0, 40, 900}) {
        const auto quantum = std::ldexp(1., exponent);
        const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(
            4, 0, quantum, 8 * quantum, exponent);
        require(bool(proof), "complete lattice rejected");
        const rgn::coordination_detail::CbsIntegralCliqueCostGain gain(*proof);
        for (std::uint64_t code = 0; code < 4096; ++code) {
            auto rest = code;
            std::vector<std::uint64_t> edges(6);
            for (auto& edge : edges) {
                edge = rest % 4;
                rest /= 4;
            }
            const auto minimum = *std::min_element(edges.begin(), edges.end());
            const auto expected = oracle(4, std::vector<std::uint64_t>(6, minimum), minimum);
            const auto optimum = oracle(4, edges, *std::max_element(edges.begin(), edges.end()));
            std::array<double, 4> unary{{0, quantum, 2 * quantum, 3 * quantum}};
            std::array<double, 6> lower{};
            std::size_t edge{};
            for (std::size_t a = 0; a < 4; ++a)
                for (std::size_t b = a + 1; b < 4; ++b) {
                    lower[edge] = unary[a] + unary[b] + static_cast<double>(edges[edge]) * quantum;
                    ++edge;
                }
            const auto actual = gain({unary, lower});
            require(actual && *actual == static_cast<double>(expected) * quantum
                        && *actual <= static_cast<double>(optimum) * quantum,
                    "physical lattice adapter overestimated objective");
            ++cases;
        }
        std::array<double, 4> unary{{0, quantum, 2 * quantum, 3 * quantum}};
        std::array<double, 6> lower{
            {2 * quantum, 3 * quantum, 4 * quantum, 4 * quantum, 5 * quantum, 6 * quantum}};
        require(gain({unary, lower}) == 3 * quantum, "four-clique odd floor lost");
        require(!gain({unary, std::span<const double>(lower).first(5)}),
                "incomplete pair coverage accepted");
        unary[0] = std::numeric_limits<double>::quiet_NaN();
        require(!gain({unary, lower}), "nonfinite unary accepted");
    }
    std::cout << "adapter_cases=" << cases << " exponents=6 coverage_refusal=6 nan_refusal=6\n";
}
} // namespace cbs_test::integral_clique_cost
