#pragma once
#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/motion/control/cbs/node_retention.h>
#include <rgn/motion/control/cbs/search/bounded_search.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/search/ees_search.h>
#include <rgn/motion/control/cbs/search/exact_search.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <utility>

namespace rgn::coordination_detail {
template <class Context, class Domain, class Selector, class Retention = CbsDefaultNodeRetention>
CbsSearchResult searchConfiguredReservationCbs(Context& context,
                                               Domain& domain,
                                               const Selector& selector,
                                               const NavigationReservationCbsSettings& settings,
                                               const Retention& retention = {}) {
    static_assert(CbsSearchStrategy<CbsExactSearch, Context, Domain, Selector, Retention>);
    static_assert(CbsSearchStrategy<CbsBoundedArrivalSearch, Context, Domain, Selector, Retention>);
    static_assert(CbsSearchStrategy<CbsEesArrivalSearch, Context, Domain, Selector, Retention>);
    using Operation =
        CbsSearchResult (*)(Context&, Domain&, const Selector&, const Retention&, double);
    static constexpr foundation_detail::StaticAlgorithmTable<
        NavigationReservationCbsSearchAlgorithm,
        Operation,
        reservationCbsSearchAlgorithms.size()>
        strategies(std::array{
            std::pair{NavigationReservationCbsSearchAlgorithm::exact,
                      &CbsExactSearch::run<Context, Domain, Selector, Retention>},
            std::pair{NavigationReservationCbsSearchAlgorithm::boundedArrival,
                      &CbsBoundedArrivalSearch::run<Context, Domain, Selector, Retention>},
            std::pair{NavigationReservationCbsSearchAlgorithm::estimatedArrival,
                      &CbsEesArrivalSearch::run<Context, Domain, Selector, Retention>}});
    const auto* operation = strategies.find(settings.searchAlgorithm);
    if (!settings.valid() || !operation)
        throw query_detail::QueryFailure(PathStatus::invalidRequest);
    return (*operation)(context, domain, selector, retention, settings.maximumObjectiveFactor);
}
} // namespace rgn::coordination_detail
