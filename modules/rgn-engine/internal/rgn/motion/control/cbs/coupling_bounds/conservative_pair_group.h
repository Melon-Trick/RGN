#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/pair_real_cost_gain.h>
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
#include <rgn/planning/core/query_failure.h>
namespace rgn::coordination_detail {
// Conversion shared by pair-only and triangle selectors. Unsupported numeric
// data is a query refusal, distinct from a complete infeasibility certificate.
inline CbsDisjointGroup
cbsConservativePairGroup(CbsPositivePair pair, double first, double second) {
    const auto gain = CbsPairRealCostGain{}(first, second, pair.lowerBound);
    if (!gain)
        throw query_detail::QueryFailure(PathStatus::budgetExceeded);
    return {pair.lowerBound - pair.current, std::nullopt, gain, pair.lowerBound};
}
struct CbsConservativePairGroup {
    template <class Context, class Node, class Oracle, class Used>
    CbsGroupSelection operator()(
        Context& context, Node& node, const Oracle&, CbsPositivePair pair, const Used&) const {
        const auto group =
            cbsConservativePairGroup(pair,
                                     context.cost(pair.first, node.options[pair.first]),
                                     context.cost(pair.second, node.options[pair.second]));
        return {CbsGroupSelectionState::ready, group, false};
    }
};
} // namespace rgn::coordination_detail
