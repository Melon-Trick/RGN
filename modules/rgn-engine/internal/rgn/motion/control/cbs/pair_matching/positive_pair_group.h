#pragma once
#include <rgn/motion/control/cbs/coupling_bounds/disjoint_group_contract.h>
namespace rgn::coordination_detail {
struct CbsPositivePairGroup {
    template <class Context, class Node, class Oracle, class Used>
    CbsGroupSelection
    operator()(Context&, Node&, const Oracle&, CbsPositivePair pair, const Used&) const {
        return {
            CbsGroupSelectionState::ready, {pair.lowerBound - pair.current, std::nullopt}, false};
    }
};
} // namespace rgn::coordination_detail
