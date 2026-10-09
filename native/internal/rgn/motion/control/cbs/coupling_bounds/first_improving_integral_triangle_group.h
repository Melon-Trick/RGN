#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/integral_triangle_cost.h>
#include <rgn/motion/control/cbs/coupling_bounds/positive_triangle_edge.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
namespace rgn::coordination_detail {
struct CbsFirstImprovingIntegralTriangleGroup {
    explicit CbsFirstImprovingIntegralTriangleGroup(
        framework_detail::ExactDyadicSumCertificate proof)
        : gain_(proof) {}

    template <class Context, class Node, CbsRetainedMatchingPairOracle Oracle, class Used>
    CbsGroupSelection operator()(Context& context,
                                 Node& node,
                                 const Oracle& oracle,
                                 CbsPositivePair pair,
                                 const Used& used) const {
        const double first = context.cost(pair.first, node.options[pair.first]),
                     second = context.cost(pair.second, node.options[pair.second]);
        const auto fallback = CbsDisjointGroup{pair.lowerBound - pair.current, std::nullopt};
        const auto bits = oracle.triangleCandidates(pair.first, pair.second);
        auto candidates = pair.first < 63 ? bits & (~std::uint64_t{0} << (pair.first + 1)) : 0;
        for (; candidates; candidates &= candidates - 1) {
            const auto c = static_cast<std::size_t>(std::countr_zero(candidates));
            context.expand();
            if (c >= context.count)
                throw query_detail::QueryFailure(PathStatus::invalidRequest);
            if (c == pair.second || used(c))
                continue;
            const auto choice = triangle(context,
                                         node,
                                         oracle,
                                         pair,
                                         c,
                                         {first, second, context.cost(c, node.options[c])},
                                         fallback);
            if (choice.state != CbsGroupSelectionState::absent)
                return choice;
        }
        return {CbsGroupSelectionState::ready, {fallback.gain, std::nullopt}, false};
    }

private:
    CbsIntegralTriangleCostGain gain_;
    template <class Context, class Node, class Oracle>
    CbsGroupSelection triangle(Context& context,
                               Node& node,
                               const Oracle& oracle,
                               CbsPositivePair pair,
                               std::size_t c,
                               std::array<double, 3> unary,
                               CbsDisjointGroup fallback) const {
        const auto ac =
            cbsPositiveTriangleEdge(context, node, oracle, pair.first, c, unary[0] + unary[2]);
        if (ac.state != CbsGroupSelectionState::ready)
            return {ac.state, {}, ac.normalized};
        const auto bc =
            cbsPositiveTriangleEdge(context, node, oracle, pair.second, c, unary[1] + unary[2]);
        if (bc.state != CbsGroupSelectionState::ready)
            return {bc.state, {}, bc.normalized};
        const auto gain = gain_({unary, {pair.lowerBound, bc.lower, ac.lower}});
        if (!gain)
            return {};
        if (*gain <= fallback.gain)
            return {};
        fallback.additional[0] = c;
        fallback.gain = *gain;
        return {CbsGroupSelectionState::ready, fallback, false};
    }
};
} // namespace rgn::coordination_detail
