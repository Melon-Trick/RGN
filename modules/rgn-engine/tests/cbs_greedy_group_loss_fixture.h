#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/pair_matching/integral_clique_disjoint.h>
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_integral_clique_matching_fixture.h"
#include "cbs_integral_clique_oracle_fixture.h"
#include "cbs_pair_matching_fixture.h"
namespace cbs_test::greedy_group_loss {
using integral_clique::require;
using namespace rgn::coordination_detail;

struct Measurement {
    double lower;
    std::size_t work, peak;
};

inline std::size_t bitmapFootprint() {
    difference_bounds::BoundedMemory memory(4096);
    {
        const std::pmr::vector<bool> bitmap(4, false, &memory);
        require(bitmap.size() == 4 && memory.liveBytes() > 0,
                "independent bitmap control did not allocate its storage");
    }
    require(memory.liveBytes() == 0, "independent bitmap control leaked its allocation");
    return memory.peak;
}

inline std::vector<std::uint64_t> weights(const std::array<std::size_t, 4>& order) {
    const std::array<std::uint64_t, 6> original{{2, 2, 0, 2, 0, 10}};
    std::vector<std::uint64_t> result(6);
    for (std::size_t a = 0; a < 4; ++a)
        for (std::size_t b = a + 1; b < 4; ++b)
            result[integral_clique_matching::Context::index(a, b)] =
                original[integral_clique_matching::Context::index(order[a], order[b])];
    return result;
}

inline Measurement measure(rgn::framework_detail::ExactDyadicSumCertificate proof,
                           const std::vector<std::uint64_t>& edges,
                           const std::array<std::size_t, 4>& order,
                           double quantum,
                           bool expanded) {
    difference_bounds::BoundedMemory memory(4096);
    std::array<double, 4> unary{};
    for (std::size_t a = 0; a < unary.size(); ++a)
        unary[a] = static_cast<double>(order[a]) * quantum;
    integral_clique_matching::Context context{4, &memory, unary, edges};
    pair_matching::Node node;
    node.options.resize(4);
    node.cost = 6 * quantum;
    const auto paid = [&](std::size_t a, std::size_t b, double current) {
        context.expand();
        return CbsMatchingPairCertificate{
            current
                + static_cast<double>(edges[integral_clique_matching::Context::index(a, b)])
                      * quantum,
            false};
    };
    const auto saved = [&](std::size_t a, std::size_t b, double current)
        -> std::optional<CbsMatchingPairCertificate> { return paid(a, b, current); };
    const auto hint = [expanded](std::size_t, std::size_t) -> std::uint64_t {
        return expanded ? 15 : 0;
    };
    const CbsRetainedMatchingPairAdapter adapter(paid, saved, hint);
    const auto result = CbsIntegralCliqueDisjointMatching(proof)(context, node, adapter);
    require(result.lowerBound && !result.normalized && memory.liveBytes() == 0,
            "greedy comparison lost its complete result or scratch ownership");
    return {*result.lowerBound, context.work, memory.peak};
}

struct Counts {
    std::size_t cases{}, losses{}, gains{}, ties{};
};

inline void compare(Counts& counts,
                    rgn::framework_detail::ExactDyadicSumCertificate proof,
                    const std::array<std::size_t, 4>& order,
                    double quantum) {
    const auto edges = weights(order);
    const auto base = measure(proof, edges, order, quantum, false);
    const auto expanded = measure(proof, edges, order, quantum, true);
    const auto optimum = integral_clique::oracle(4, edges, 10);
    const auto exact = static_cast<double>(6 + optimum) * quantum;
    require(base.lower >= 6 * quantum && base.lower <= exact && expanded.lower >= 6 * quantum
                && expanded.lower <= exact,
            "a greedy fold exceeded the independent integer-cover optimum");
    const auto expectedPeak = bitmapFootprint();
    require(base.peak == expectedPeak && expanded.peak == expectedPeak,
            "local group comparison introduced another scratch pool");
    ++counts.cases;
    if (expanded.lower < base.lower)
        ++counts.losses;
    else if (expanded.lower > base.lower)
        ++counts.gains;
    else
        ++counts.ties;
    if (order == std::array<std::size_t, 4>{{0, 1, 2, 3}})
        require(base.lower == 18 * quantum && expanded.lower == 9 * quantum
                    && exact == 18 * quantum,
                "the paid local 2-to-3 gain no longer reproduces the global 12-to-3 loss");
}

inline Counts verify() {
    Counts counts;
    for (int exponent : {-1074, -1022, -17, 0, 40, 900}) {
        const auto quantum = std::ldexp(1., exponent);
        const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(
            4, 0, quantum, 16 * quantum, exponent);
        require(bool(proof), "greedy comparison lattice refused");
        std::array<std::size_t, 4> order{{0, 1, 2, 3}};
        do {
            compare(counts, *proof, order, quantum);
        } while (std::next_permutation(order.begin(), order.end()));
    }
    require(counts.cases == 144 && counts.losses > 0 && counts.gains > 0 && counts.ties > 0,
            "greedy order/scale counterexamples disappeared");
    std::cout << "greedy_group_cases=" << counts.cases << " losses=" << counts.losses
              << " gains=" << counts.gains << " ties=" << counts.ties
              << " permutations=24 exponents=6 peak_bytes=" << bitmapFootprint() << '\n';
    return counts;
}
} // namespace cbs_test::greedy_group_loss
