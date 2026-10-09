#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/first_improving_integral_triangle_group.h>
#include <rgn/motion/control/cbs/coupling_bounds/integral_clique_cost.h>
#include <rgn/motion/control/cbs/coupling_bounds/positive_triangle_edge.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
namespace rgn::coordination_detail {
// Supported local cover: a certified triangle plus at most one fourth unused
// member. History only filters paid retained probes; unknown/evicted declines.
// No complete global graph, host, callback or scratch pool is retained.
class CbsFirstImprovingIntegralCliqueGroup {
public:
    explicit CbsFirstImprovingIntegralCliqueGroup(framework_detail::ExactDyadicSumCertificate proof)
        : triangle_(proof), gain_(proof) {}
    template <class Context, class Node, CbsRetainedMatchingPairOracle Oracle, class Used>
    CbsGroupSelection operator()(Context& context,
                                 Node& node,
                                 const Oracle& oracle,
                                 CbsPositivePair pair,
                                 const Used& used) const {
        const auto selected = triangle_(context, node, oracle, pair, used);
        if (selected.state != CbsGroupSelectionState::ready || !selected.group.additional[0])
            return selected;
        const auto c = *selected.group.additional[0];
        auto bits = oracle.triangleCandidates(pair.first, pair.second)
                    & oracle.triangleCandidates(pair.first, c)
                    & oracle.triangleCandidates(pair.second, c);
        bits = c < 63 ? bits & (~std::uint64_t{0} << (c + 1)) : 0;
        for (; bits; bits &= bits - 1) {
            context.expand();
            const auto d = static_cast<std::size_t>(std::countr_zero(bits));
            if (d >= context.count)
                throw query_detail::QueryFailure(PathStatus::invalidRequest);
            if (d == pair.first || d == pair.second || d == c || used(d))
                continue;
            auto extended = extend(context, node, oracle, pair, c, d, selected);
            if (extended.state != CbsGroupSelectionState::absent)
                return extended;
        }
        return selected;
    }

private:
    CbsFirstImprovingIntegralTriangleGroup triangle_;
    CbsIntegralCliqueCostGain gain_;
    template <class Context, class Node, class Oracle>
    CbsGroupSelection extend(Context& context,
                             Node& node,
                             const Oracle& oracle,
                             CbsPositivePair pair,
                             std::size_t c,
                             std::size_t d,
                             CbsGroupSelection selected) const {
        const std::array<std::size_t, 4> members{{pair.first, pair.second, c, d}};
        std::array<double, 4> unary{};
        for (std::size_t i = 0; i < members.size(); ++i)
            unary[i] = context.cost(members[i], node.options[members[i]]);
        std::array<double, 6> lower{};
        lower[0] = pair.lowerBound;
        constexpr std::array<std::array<std::size_t, 2>, 5> edges{
            {{{0, 2}}, {{0, 3}}, {{1, 2}}, {{1, 3}}, {{2, 3}}}};
        for (std::size_t i = 0; i < edges.size(); ++i) {
            const auto a = edges[i][0], b = edges[i][1];
            const auto edge = cbsPositiveTriangleEdge(
                context, node, oracle, members[a], members[b], unary[a] + unary[b]);
            if (edge.state != CbsGroupSelectionState::ready)
                return {edge.state, {}, edge.normalized};
            lower[i + 1] = edge.lower;
        }
        const auto gain = gain_({unary, lower});
        if (!gain || *gain <= selected.group.gain)
            return {};
        selected.group.gain = *gain;
        selected.group.additional[1] = d;
        return selected;
    }
};
} // namespace rgn::coordination_detail
