#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/pair_matching/positive_pair_group.h>
namespace rgn::coordination_detail {
// Only composition holding the complete same-snapshot arrival-lattice proof
// may select exact arithmetic. This is not inferred from callback type, cache
// scalars, actor identities, counts or scenes. The common traversal is unchanged.
class CbsExactDyadicDisjointPairMatching {
public:
    explicit CbsExactDyadicDisjointPairMatching(framework_detail::ExactDyadicSumCertificate) {}
    template <class Context,
              class Node,
              CbsMatchingPairOracle Oracle,
              CbsPairWorkEligibility<Context, Node> Eligibility = CbsPhysicalPairWorkEligibility>
    CbsPairMatchingResult operator()(Context& context,
                                     Node& node,
                                     const Oracle& certificate,
                                     const Eligibility& eligible = {}) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, certificate, CbsPositivePairGroup{}, sum, eligible);
    }
};
} // namespace rgn::coordination_detail
