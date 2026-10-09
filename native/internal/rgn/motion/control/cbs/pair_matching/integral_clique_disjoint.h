#pragma once
#include <rgn/framework/math/exact_dyadic_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_improving_integral_clique_group.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/pair_matching/retained_matching_pair_contract.h>
namespace rgn::coordination_detail {
class CbsIntegralCliqueDisjointMatching {
public:
    explicit CbsIntegralCliqueDisjointMatching(framework_detail::ExactDyadicSumCertificate proof)
        : proof_(proof) {}
    template <class Context,
              class Node,
              CbsRetainedMatchingPairOracle Oracle,
              CbsPairWorkEligibility<Context, Node> Eligibility = CbsPhysicalPairWorkEligibility>
    CbsPairMatchingResult operator()(Context& context,
                                     Node& node,
                                     const Oracle& oracle,
                                     const Eligibility& eligible = {}) const {
        CbsNativeGroupObjectiveSum sum(node.cost);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, oracle, CbsFirstImprovingIntegralCliqueGroup(proof_), sum, eligible);
    }

    framework_detail::ExactDyadicSumCertificate completeObjectiveProof() const noexcept {
        return proof_;
    }

private:
    framework_detail::ExactDyadicSumCertificate proof_;
};
} // namespace rgn::coordination_detail
