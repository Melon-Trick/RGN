#pragma once
#include <rgn/motion/control/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/pair_matching/positive_pair_group.h>
namespace rgn::coordination_detail {
// Composition of the existing pair selection/objective with shared traversal.
struct CbsFirstPositiveDisjointPairMatching {
    template <class Context, class Node, CbsMatchingPairOracle Oracle>
    CbsPairMatchingResult
    operator()(Context& context, Node& node, const Oracle& certificate) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        static_assert(CbsDisjointGroupTraversal<CbsFirstPositiveDisjointGroups,
                                                Context,
                                                Node,
                                                Oracle,
                                                CbsPositivePairGroup,
                                                CbsNativeGroupObjectiveSum>);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, certificate, CbsPositivePairGroup{}, sum);
    }
};
} // namespace rgn::coordination_detail
