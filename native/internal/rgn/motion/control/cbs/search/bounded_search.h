#pragma once
#include <rgn/motion/control/cbs/search/bounded_factory.h>
#include <rgn/motion/control/reservation_cbs_search.h>
namespace rgn::coordination_detail {
// On complete finite domains with admissible floors and exact goal costs, focal
// eligibility guarantees goal cost <= factor * minimum feasible catalog objective.
// This bounds the prepared objective, not arbitrary physical execution latency.
struct CbsBoundedArrivalSearch {
    template <class Context, class Domain, class Selector, class Retention>
    static CbsSearchResult run(Context& context,
                               Domain& domain,
                               const Selector& selector,
                               const Retention& retention,
                               double factor) {
        return searchReservationCbs(
            context, domain, selector, retention, CbsBoundedArrivalOpenFactory(factor));
    }
};
} // namespace rgn::coordination_detail
