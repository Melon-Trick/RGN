#pragma once
#include <rgn/framework/math/nonnegative_float_bounds.h>
#include <rgn/motion/control/cbs/coupling_bounds/conservative_objective_sum.h>
#include <rgn/motion/control/cbs/coupling_bounds/conservative_pair_group.h>
#include <rgn/motion/control/cbs/coupling_bounds/first_positive_disjoint_groups.h>
#include <rgn/motion/control/cbs/coupling_bounds/native_objective_sum.h>
#include <rgn/motion/control/cbs/pair_matching/positive_pair_group.h>
#include <rgn/planning/core/query_failure.h>
namespace rgn::coordination_detail {
// Same first-positive pair packing; enclose the whole floating objective rather
// than publishing raw pair differences as a canonical n-term arrival floor.
struct CbsFirstPositiveDisjointPairMatching {
    template <class Context,
              class Node,
              CbsMatchingPairOracle Oracle,
              CbsPairWorkEligibility<Context, Node> Eligibility = CbsPhysicalPairWorkEligibility>
    CbsPairMatchingResult operator()(Context& context,
                                     Node& node,
                                     const Oracle& oracle,
                                     const Eligibility& eligible = {}) const {
        if (context.count < 2) {
            CbsNativeGroupObjectiveSum sum(node.cost);
            return CbsFirstPositiveDisjointGroups{}(
                context, node, oracle, CbsPositivePairGroup{}, sum, eligible);
        }
        if (!framework_detail::NonnegativeFloatBounds::sumRelativeError(context.count))
            throw query_detail::QueryFailure(PathStatus::invalidRequest);
        CbsConservativeGroupObjectiveSum sum(node.cost, context.count);
        static_assert(CbsDisjointGroupTraversal<CbsFirstPositiveDisjointGroups,
                                                Context,
                                                Node,
                                                Oracle,
                                                CbsConservativePairGroup,
                                                CbsConservativeGroupObjectiveSum>);
        return CbsFirstPositiveDisjointGroups{}(
            context, node, oracle, CbsConservativePairGroup{}, sum, eligible);
    }
};
} // namespace rgn::coordination_detail
