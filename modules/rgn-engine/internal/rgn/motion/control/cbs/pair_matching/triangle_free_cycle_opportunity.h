#pragma once
#include <rgn/framework/graph/triangle_free_cycle.h>
#include <rgn/motion/control/cbs/coupling_bounds/current_retained_identity_graph.h>
#include <rgn/motion/control/cbs/pair_matching/retained_identity_opportunity.h>
#include <rgn/motion/control/cbs/pair_matching/matching_refinement_eligibility_contract.h>
namespace rgn::coordination_detail {
// Composition of two metadata opportunities. Neither grants a cost, admission
// credit or feasibility. Existing opportunities remain primary; the structural
// extension is generic across actor/body/order/world. Paid bound/max unchanged.
struct CbsTriangleFreeCycleOpportunity {
    CbsRetainedIdentityOpportunity primary;
    template <CbsPairCachedHistorySource Source, class Hint, CbsPairHistoryIdentityQuery Query>
    bool operator()(const Source& source,
                    const Hint& hints,
                    const Query& query,
                    std::size_t count) const noexcept {
        if (primary(source, hints, query, count))
            return true;
        const auto graph = CbsCurrentRetainedIdentityGraph::collect(source, query, count);
        return graph
               && framework_detail::triangleFreeCyclicComponent(count, *graph).value_or(false);
    }
};
} // namespace rgn::coordination_detail
