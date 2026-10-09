#pragma once
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/exact_unary_arrival_units.h>
#include <rgn/motion/control/cbs/coupling_bounds/integer_weight_assignment_bound.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <span>
#include <type_traits>
#include <vector>

#include "assignment_bound_protocol_fixture.h"
namespace cbs_test::integer_weight_bound {
using namespace rgn::coordination_detail;
using integral_clique::require;
using Graph = std::array<std::uint64_t, 16>;
using Edges = std::array<std::uint64_t, 6>;
inline Graph graph(const Edges& edges, const std::array<std::size_t, 4>& order) {
    Graph weights{};
    for (std::size_t a = 0; a < 4; ++a)
        for (std::size_t b = a + 1; b < 4; ++b) {
            const auto first = std::min(order[a], order[b]);
            const auto second = std::max(order[a], order[b]);
            const auto gain = edges[integral_clique_matching::Context::index(first, second)];
            weights[a * 4 + b] = weights[b * 4 + a] = gain;
        }
    return weights;
}
inline void compare(const Graph& weights, int exponent, std::uint64_t optimum) {
    const auto quantum = std::ldexp(1., exponent);
    const auto proof = rgn::framework_detail::ExactDyadicSumCertificate::admit(
        4, 0, quantum, 16 * quantum, exponent);
    require(bool(proof), "integer graph lattice refused");
    difference_bounds::BoundedMemory memory(4096);
    assignment_bound_protocol::Context context{4, &memory};
    const rgn::framework_detail::PrimalDualAssignment assignment;
    const CbsIntegerWeightAssignmentBound bound(*proof, assignment);
    static_assert(CbsIntegerWeightGraphBound<decltype(bound), decltype(context)>);
    const auto result = bound(context, 6 * quantum, weights);
    require(result && result->lowerBound && !result->normalized,
            "certified graph declined or normalized");
    const auto units = proof->integerUnits(*result->lowerBound);
    require(units && *units >= 6 && *units <= 6 + optimum,
            "integer graph exceeded independent demand enumeration");
    require(memory.liveBytes() == 0 && context.unaryReads == 0,
            "graph kernel retained scratch or read pair/unary costs");
}
inline void matrices() {
    std::size_t cases{};
    for (unsigned mask = 0; mask < 64; ++mask) {
        Edges edges{};
        for (unsigned i = 0; i < 6; ++i)
            edges[i] = (mask >> i) & 1U;
        const auto optimum =
            integral_clique::oracle(4, std::vector<std::uint64_t>(edges.begin(), edges.end()), 1);
        std::array<std::size_t, 4> order{{0, 1, 2, 3}};
        do {
            for (int exponent : {-1074, -1022, -17, 0, 40, 900}) {
                compare(graph(edges, order), exponent, optimum);
                ++cases;
            }
        } while (std::next_permutation(order.begin(), order.end()));
    }
    require(cases == 9216, "integer graph matrix coverage changed");
    std::cout << "integer_weight_graph_cases=" << cases << " independent_graphs=64\n";
}
inline void refusals() {
    difference_bounds::BoundedMemory memory(4096);
    assignment_bound_protocol::Context context{4, &memory};
    const rgn::framework_detail::PrimalDualAssignment assignment;
    const CbsIntegerWeightAssignmentBound bound(assignment_bound_protocol::proof(), assignment);
    Graph weights{};
    const auto result = bound(context, -0., weights);
    require(result && result->lowerBound && std::signbit(*result->lowerBound) && memory.peak == 0
                && context.work == 0,
            "zero graph changed signed zero or admitted workspace");
    for (double base : {-1.,
                        .5,
                        std::numeric_limits<double>::infinity(),
                        std::numeric_limits<double>::quiet_NaN()})
        require(!bound(context, base, weights), "unsupported graph objective accepted");
    require(!bound(context, 0., std::span<const std::uint64_t>(weights).first(15)),
            "truncated graph accepted");
    weights[1] = weights[4] = std::uint64_t{1} << 53;
    require(!bound(context, 0., weights), "inexact assignment weight accepted");
    context.count = 65;
    require(!bound(context, 0., weights) && context.work == 0 && memory.peak == 0,
            "unsupported graph extent performed work");
    context.count = 0;
    require(bound(context, 0., {}).has_value(), "empty admitted graph declined");
}
inline void unary() {
    difference_bounds::BoundedMemory memory(4096);
    assignment_bound_protocol::Context context{4, &memory};
    pair_matching::Node node;
    node.options.resize(4);
    const CbsExactUnaryArrivalUnits convert(assignment_bound_protocol::proof());
    static_assert(CbsExactUnaryUnits<decltype(convert), decltype(context), decltype(node)>);
    {
        const auto values = convert(context, node);
        require(values && values->size() == 4 && (*values)[3] == 3 && context.unaryReads == 4
                    && memory.liveBytes() == 4 * sizeof(std::uint64_t),
                "unary ownership/read contract changed");
    }
    require(memory.liveBytes() == 0, "unary conversion retained scratch");
    context.values[1] = .5;
    require(!convert(context, node) && context.unaryReads == 6 && memory.liveBytes() == 0,
            "off-lattice unary did not stop and release");
}
inline void verify() {
    matrices();
    refusals();
    unary();
    std::cout << "integer_weight_graph_refusals=7 signed_zero=passed empty=passed unary_reads=6\n";
}
} // namespace cbs_test::integer_weight_bound
