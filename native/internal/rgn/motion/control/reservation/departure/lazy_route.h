#pragma once

#include <rgn/motion/control/reservation/departure/search_contract.h>

namespace rgn::motion_detail {
template <ReservationDepartureTickSeed Seed>
class ReservationLazyRouteDeparture {
public:
    explicit ReservationLazyRouteDeparture(Seed seed = {}) : seed_(seed) {}

    template <class Accept, class Expand>
    [[nodiscard]] std::optional<ReservationDepartureOption>
    operator()(std::span<const NavigationPreparedReservation> routes,
               std::size_t route,
               std::optional<ReservationDepartureOption> after,
               std::optional<ReservationDepartureOption> ceiling,
               std::size_t maximum,
               double quantum,
               const Accept& accept,
               const Expand& expand) const {
        const auto first = after ? seed_(reservationArrival(routes, *after, quantum),
                                         reservationArrival(routes, {route, 0}, quantum),
                                         quantum,
                                         maximum)
                                 : std::optional<std::size_t>{0};
        if (!first)
            return std::nullopt;
        for (auto tick = *first;; ++tick) {
            expand();
            const ReservationDepartureOption option{route, tick};
            if (ceiling && !reservationOptionBefore(routes, option, *ceiling, quantum))
                return std::nullopt;
            if ((!after || reservationOptionBefore(routes, *after, option, quantum))
                && accept(option))
                return option;
            if (tick == maximum)
                return std::nullopt;
        }
    }

private:
    Seed seed_;
};
} // namespace rgn::motion_detail
