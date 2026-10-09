#pragma once
#include <rgn/framework/assignment/primal_dual_assignment.h>
#include <rgn/motion/control/cbs/pairs/pair_metadata_source.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_assignment_bound.h>
#include <rgn/motion/control/cbs/pair_matching/matching_objective_proof_contract.h>
#include <rgn/motion/control/cbs/pair_matching/matching_refinement_contract.h>
#include <rgn/motion/control/cbs/coupling_bounds/cycle_retention_contract.h>
#include <rgn/motion/control/cbs/pairs/positive_observation_contract.h>
#include <rgn/motion/control/cbs/coupling_bounds/retained_graph_bound_contract.h>

#include <algorithm>
namespace rgn::coordination_detail {
struct CbsMonotoneRetainedRefinement {
    template <class Matching, class Context, class Node, class Owner, class Query, class Retained>
    CbsPairMatchingResult operator()(const Matching& matching,
                                     bool opportunity,
                                     CbsPairMatchingResult original,
                                     Context& context,
                                     Node& node,
                                     Owner& owner,
                                     const Query& query,
                                     const Retained& retained) const {
        if (!original.lowerBound || original.normalized || !opportunity
            || context.count > CbsPairCycleWordLayout::actors)
            return original;
        if constexpr (!CbsPairPositiveObservationStorage<Owner>
                      || !CbsMatchingObjectiveProofProvider<Matching>)
            return original;
        else {
            const CbsPairMetadataSource source(owner);
            const framework_detail::PrimalDualAssignment assignment;
            const CbsRetainedAssignmentBound bound(matching.completeObjectiveProof(), assignment);
            static_assert(CbsRetainedGraphBound<decltype(bound),
                                                Context,
                                                Node,
                                                decltype(source),
                                                Query,
                                                Retained>);
            const auto alternative = bound(context, node, source, query, retained);
            if (alternative) {
                if (!alternative->lowerBound)
                    return *alternative;
                original.lowerBound = std::max(*original.lowerBound, *alternative->lowerBound);
            }
            return original;
        }
    }
};
} // namespace rgn::coordination_detail
