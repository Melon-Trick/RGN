#pragma once
#include <rgn/motion/control/reservation_cbs_search.h>
namespace rgn::coordination_detail {
struct CbsExactSearch {
    template <class Context, class Domain, class Selector, class Retention>
    static CbsSearchResult run(Context& context,
                               Domain& domain,
                               const Selector& selector,
                               const Retention& retention,
                               double) {
        return searchReservationCbs(context, domain, selector, retention);
    }
};
} // namespace rgn::coordination_detail
