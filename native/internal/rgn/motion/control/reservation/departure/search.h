#pragma once

#include <rgn/motion/control/reservation/departure/default_search.h>

namespace rgn::motion_detail {
/// Common low-level enumeration for a single immutable forecast or a finite route catalog.
/// accept checks the candidate against unchanged third-party occupancy. Inter-agent conflicts
/// and high-level branching remain in the existing scheduler, outside this input adapter.
template <class Accept, class Expand, class Search>
    requires ReservationRouteDepartureSearch<Search, Accept, Expand>
[[nodiscard]] std::optional<ReservationDepartureOption>
earliestReservationDeparture(ReservationRouteReadView routes,
                             std::optional<ReservationDepartureOption> after,
                             const NavigationReservationRecoverySettings& recovery,
                             std::size_t delaySteps,
                             double quantum,
                             const Accept& accept,
                             const Expand& expand,
                             std::optional<std::size_t> selectedRoute,
                             const Search& search) {
    std::optional<ReservationDepartureOption> best;
    // Decode the optional selection into an ordinary half-open range before
    // enumeration. GCC 13 may otherwise emit a branch on the disengaged payload
    // before testing its presence flag; both outcomes converge, but Memcheck
    // correctly observes that machine-level undefined branch. No payload storage
    // is initialized or hidden from instrumentation by this representation.
    // For R immutable routes: O(R) visits without a selection and O(1) with one,
    // replacing R skipped-loop visits in the selected case. Auxiliary/retained
    // space is O(1), with no allocation/reclamation. These bounds exclude the
    // unchanged search/accept/expand callbacks and their physical work. Invalid
    // selections, including size_t::max(), invoke none of those callbacks; valid
    // routes retain their order, options and cumulative charges. Since first is
    // below last, first + 1 cannot overflow. Retained before/after evidence:
    // test/benchmarks/reports/cbs-route-range-20261022 (no CPU/RSS gain claimed).
    std::size_t first{};
    auto last = routes.size();
    if (selectedRoute) {
        if (*selectedRoute >= last)
            return best;
        first = *selectedRoute;
        last = first + 1;
    }
    for (auto route = first; route < last; ++route) {
        const auto& candidate = routes[route];
        const bool canWait = reservationCanDelay(candidate, recovery);
        const auto maximum = canWait ? delaySteps : 0;
        if (const auto option =
                search(routes, route, after, best, maximum, quantum, accept, expand))
            best = option;
    }
    return best;
}

template <class Accept, class Expand>
[[nodiscard]] std::optional<ReservationDepartureOption>
earliestReservationDeparture(ReservationRouteReadView routes,
                             std::optional<ReservationDepartureOption> after,
                             const NavigationReservationRecoverySettings& recovery,
                             std::size_t delaySteps,
                             double quantum,
                             const Accept& accept,
                             const Expand& expand,
                             std::optional<std::size_t> selectedRoute = std::nullopt) {
    return earliestReservationDeparture(routes,
                                        after,
                                        recovery,
                                        delaySteps,
                                        quantum,
                                        accept,
                                        expand,
                                        selectedRoute,
                                        ReservationCanonicalRouteDeparture{});
}
} // namespace rgn::motion_detail
