#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/pair_matching/integral_clique_disjoint.h>
#include <rgn/motion/control/reservation/departure/options.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/motion/control/cbs/pair_matching/matching_contract.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_failure.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <vector>

#include "cbs_difference_bounds_fixture.h"
#include "cbs_disjoint_group_fixture.h"
#include "cbs_integral_clique_oracle_fixture.h"
#include "cbs_pair_matching_fixture.h"
namespace cbs_test::integral_clique_matching {
using integral_clique::oracle;
using integral_clique::require;

using namespace rgn::coordination_detail;
struct SecondMembership {
    std::size_t mode;
    template <class Context, class Node, class Oracle, class Used>
    CbsGroupSelection operator()(Context& context,
                                 Node& node,
                                 const Oracle& oracle,
                                 CbsPositivePair pair,
                                 const Used& used) const {
        auto result = cbs_test::disjoint_groups::Selector{mode == 11 ? 1 : mode}(
            context, node, oracle, pair, used);
        result.group.additional[1] = result.group.additional[0];
        if (mode != 11)
            result.group.additional[0].reset();
        return result;
    }
};
inline void secondMembership() {
    std::size_t cases{};
    for (std::size_t mode : {6U, 7U, 8U, 9U, 11U})
        for (std::size_t count : {8U, 24U})
            for (std::size_t seed : {0U, 3U, 7U, 17U}) {
                const auto result = cbs_test::pair_matching::run(
                    cbs_test::disjoint_groups::Composition<SecondMembership>{{mode}},
                    count,
                    seed,
                    0,
                    10000,
                    rgn::PathStatus::budgetExceeded);
                require(result.status == rgn::PathStatus::invalidRequest,
                        "second/duplicate member admitted");
                ++cases;
            }
    std::cout << "second_membership_refusals=" << cases << '\n';
}
struct Context {
    std::size_t count{4};
    std::pmr::memory_resource* memory;
    std::array<double, 4> unary;
    const std::vector<std::uint64_t>& edges;
    std::size_t work{}, limit{100000};
    static std::size_t index(std::size_t a, std::size_t b) {
        if (b < a)
            std::swap(a, b);
        return a * (7 - a) / 2 + b - a - 1;
    }
    void expand() {
        if (++work > limit)
            throw rgn::query_detail::QueryFailure(rgn::PathStatus::budgetExceeded);
    }
    double cost(std::size_t a, rgn::motion_detail::ReservationDepartureOption) {
        return unary[a];
    }
    bool conflict(std::size_t a,
                  rgn::motion_detail::ReservationDepartureOption,
                  std::size_t b,
                  rgn::motion_detail::ReservationDepartureOption) {
        return edges[index(a, b)] > 0;
    }
};
inline void prefixes(const std::vector<std::uint64_t>& edges) {
    const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(4, 0, 1., 16., 0);
    require(bool(proof), "prefix proof refused");
    cbs_test::difference_bounds::BoundedMemory memory(4096);
    for (std::size_t limit = 0; limit < 64; ++limit) {
        Context context{4, &memory, {{0, 1, 2, 3}}, edges, 0, limit};
        cbs_test::pair_matching::Node node;
        node.options.resize(4);
        node.cost = 6.;
        const auto oracle = [&](std::size_t a, std::size_t b, double current) {
            context.expand();
            return CbsMatchingPairCertificate{
                current + static_cast<double>(edges[Context::index(a, b)]), false};
        };
        const auto saved = [&](std::size_t a, std::size_t b, double current)
            -> std::optional<CbsMatchingPairCertificate> { return oracle(a, b, current); };
        const auto hint = [](std::size_t, std::size_t) -> std::uint64_t { return 15; };
        const CbsRetainedMatchingPairAdapter adapter(oracle, saved, hint);
        try {
            static_cast<void>(CbsIntegralCliqueDisjointMatching(*proof)(context, node, adapter));
        } catch (const rgn::query_detail::QueryFailure& failure) {
            require(failure.status == rgn::PathStatus::budgetExceeded && context.work == limit + 1,
                    "clique budget prefix altered");
        }
        require(memory.liveBytes() == 0, "clique scratch leaked after budget prefix");
    }
}

inline void verify() {
    cbs_test::disjoint_groups::substitutions();
    secondMembership();
    std::size_t cases{}, strict{};
    for (int exponent : {-1074, -1022, -17, 0, 40, 900}) {
        const auto quantum = std::ldexp(1., exponent);
        const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(
            4, 0, quantum, 16 * quantum, exponent);
        require(bool(proof), "matching proof refused");
        for (std::uint64_t code = 0; code < 4096; ++code) {
            auto rest = code;
            std::vector<std::uint64_t> edges(6);
            for (auto& edge : edges) {
                edge = rest % 4;
                rest /= 4;
            }
            const auto expected = oracle(4, edges, *std::max_element(edges.begin(), edges.end()));
            cbs_test::difference_bounds::BoundedMemory memory(4096);
            Context context{4, &memory, {{0, quantum, 2 * quantum, 3 * quantum}}, edges};
            cbs_test::pair_matching::Node node;
            node.options.resize(4);
            node.cost = 6 * quantum;
            const auto paid = [&](std::size_t a, std::size_t b, double current) {
                context.expand();
                return CbsMatchingPairCertificate{
                    current + static_cast<double>(edges[Context::index(a, b)]) * quantum, false};
            };
            const auto saved = [&](std::size_t a, std::size_t b, double current)
                -> std::optional<CbsMatchingPairCertificate> { return paid(a, b, current); };
            const auto hint = [](std::size_t, std::size_t) -> std::uint64_t { return 15; };
            const CbsRetainedMatchingPairAdapter adapter(paid, saved, hint);
            const auto actual = CbsIntegralCliqueDisjointMatching(*proof)(context, node, adapter);
            require(actual.lowerBound && !actual.normalized && *actual.lowerBound >= node.cost
                        && *actual.lowerBound
                               <= node.cost + static_cast<double>(expected) * quantum,
                    "four-member matching overestimated independent feasible objective");
            require(memory.liveBytes() == 0, "matching scratch retained");
            if (code == 1365) {
                require(*actual.lowerBound == 9 * quantum,
                        "complete unit clique did not strengthen triangle");
                ++strict;
            }
            ++cases;
        }
    }
    prefixes(std::vector<std::uint64_t>(6, 1));
    std::cout << "matching_cases=" << cases << " strict_four_cliques=" << strict
              << " budget_prefixes=64\n";
}
} // namespace cbs_test::integral_clique_matching
