#pragma once
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/motion/control/reservation/candidate_view.h>
#include <cstddef>
namespace rgn::coordination_detail {
struct CbsDomainCompositionInput {
    motion_detail::ReservationCandidateView agents;
    const NavigationReservationCbsSettings& settings;
    std::size_t delaySteps, maximumRoutes;
    double quantum, horizon, seconds;
};
class CbsPhysicalDomainComposition {
public:
    template <class Context, CbsPairConflictOracle Witness, CbsWorkAdmission Expand,
              class Enrich, class Search>
    CbsSearchResult run(const CbsDomainCompositionInput&, Context& context,
                        const Witness&, const Expand&, const Enrich&, const Search& search) const {
        ReservationCbsOptionDomain domain;
        static_assert(CbsDomainSearchOperation<Search, Context, decltype(domain)>);
        return search(context, domain);
    }
};
}
