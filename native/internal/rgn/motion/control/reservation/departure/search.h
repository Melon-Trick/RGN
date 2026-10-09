#pragma once

#include <rgn/motion/control/reservation/departure/default_search.h>

namespace rgn::motion_detail {
/// Common low-level enumeration for a single immutable forecast or a finite route catalog.
/// accept checks the candidate against unchanged third-party occupancy. Inter-agent conflicts
/// and high-level branching remain in the existing scheduler, outside this input adapter.
template <class Accept, class Expand, class Search>
    requires ReservationRouteDepartureSearch<Search, Accept, Expand>
[[nodiscard]] std::optional<ReservationDepartureOption>
earliestReservationDeparture(std::span<const NavigationPreparedReservation> routes,
                             std::optional<ReservationDepartureOption> after,
                             const NavigationReservationRecoverySettings& recovery,
                             std::size_t delaySteps,
                             double quantum,
                             const Accept& accept,
                             const Expand& expand,
                             std::optional<std::size_t> selectedRoute,
                             const Search& search) {
    std::optional<ReservationDepartureOption> best;
    for (std::size_t route = 0; route < routes.size(); ++route) {
        if (selectedRoute && *selectedRoute != route)
            continue;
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
earliestReservationDeparture(std::span<const NavigationPreparedReservation> routes,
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
