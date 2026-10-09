#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_improving_integral_triangle_group.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
namespace rgn::coordination_detail {
class CbsIntegralTriangleDisjointMatching {
public:
    explicit CbsIntegralTriangleDisjointMatching(framework_detail::ExactDyadicSumCertificate proof)
        : proof_(proof) {}
    template <class Context, class Node, CbsRetainedMatchingPairOracle Oracle>
    CbsPairMatchingResult operator()(Context& context, Node& node, const Oracle& oracle) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, oracle, CbsFirstImprovingIntegralTriangleGroup(proof_), sum);
    }

private:
    framework_detail::ExactDyadicSumCertificate proof_;
};
} // namespace rgn::coordination_detail
