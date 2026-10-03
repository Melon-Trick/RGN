#pragma once

#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/motion/control/reservation_cbs_departure.h>
#include <rgn/motion/control/reservation_departure_search.h>

namespace rgn::coordination_detail {
// Admit an already propagated minimum once before the shared lazy enumerator.
// Rejected minima become strict exclusions, preserving existing charge/order
// semantics. Geometry/diagnostics stay in the injected acceptance service.
// Catalogs, recovery and callbacks are borrowed under the snapshot read lock;
// no allocation, copied algorithm, or additional execution poll is introduced.
template <CbsDepartureAcceptance Accept, class Expand>
    requires std::invocable<const Expand&>
class CbsEarliestDeparture {
public:
    CbsEarliestDeparture(motion_detail::ReservationCandidateView agents,
                         const NavigationReservationRecoverySettings& recovery,
                         std::size_t delaySteps,
                         double quantum,
                         const Accept& accept,
                         const Expand& expand)
        : agents_(agents), recovery_(recovery), delaySteps_(delaySteps), quantum_(quantum),
          accept_(accept), expand_(expand) {}

    [[nodiscard]] std::optional<motion_detail::ReservationDepartureOption>
    operator()(std::size_t agent,
               std::optional<motion_detail::ReservationDepartureOption> after,
               std::span<const CbsFixedOccupancy> fixed,
               std::optional<motion_detail::ReservationDepartureOption> minimum,
               std::optional<std::size_t> selectedRoute = std::nullopt) const {
        using Option = motion_detail::ReservationDepartureOption;
        const auto routes = agents_.routes(agent);
        const auto accept = [&](Option option) { return accept_(agent, option, fixed); };
        if (!after && minimum && (!selectedRoute || minimum->route == *selectedRoute)) {
            const auto maximum =
                motion_detail::reservationCanDelay(routes[minimum->route], recovery_) ? delaySteps_
                                                                                      : 0;
            if (minimum->tick <= maximum && accept(*minimum))
                return minimum;
            after = minimum;
        }
        return motion_detail::earliestReservationDeparture(
            routes,
            after,
            recovery_,
            delaySteps_,
            quantum_,
            [&](Option option) {
                return (!minimum
                        || !motion_detail::reservationOptionBefore(
                            routes, option, *minimum, quantum_))
                       && accept(option);
            },
            expand_,
            selectedRoute);
    }

private:
    motion_detail::ReservationCandidateView agents_;
    const NavigationReservationRecoverySettings& recovery_;
    std::size_t delaySteps_;
    double quantum_;
    const Accept& accept_;
    const Expand& expand_;
};
} // namespace rgn::coordination_detail
