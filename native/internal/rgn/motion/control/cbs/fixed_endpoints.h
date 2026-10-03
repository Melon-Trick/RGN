#pragma once

#include <rgn/motion/control/reservation_candidate_view.h>
#include <rgn/navigation/foundation/distance.h>

#include <optional>

namespace rgn::coordination_detail {
// Borrow validated nonempty physical catalogs and charge each pair in original
// participant order. Initial occupancy is common to all routes; a held goal is
// fixed only when both destination-region capabilities are absent. A returned
// witness proves that departure choices cannot separate these endpoints.
// Absence does not certify moving trajectories: the shared oracle still must.
// No allocation, input mutation, retained callback or metric/result publication.
template <class Expand>
[[nodiscard]] std::optional<NavigationReservationConflict>
cbsFixedEndpointConflict(motion_detail::ReservationCandidateView agents,
                         float trackingMargin,
                         double now,
                         double horizon,
                         const Expand& expand) {
    for (std::size_t a = 0; a < agents.size(); ++a)
        for (std::size_t b = a + 1; b < agents.size(); ++b) {
            expand();
            const auto firstRoutes = agents.routes(a);
            const auto secondRoutes = agents.routes(b);
            const auto separation =
                static_cast<double>(firstRoutes.front().execution.radius + trackingMargin)
                + static_cast<double>(secondRoutes.front().execution.radius + trackingMargin);
            const auto& first = firstRoutes.front().schedule.points;
            const auto& second = secondRoutes.front().schedule.points;
            const bool initial =
                geometry_detail::distanceDouble(first.front().position, second.front().position)
                <= separation;
            if (initial
                || (!agents.destination(a) && !agents.destination(b)
                    && geometry_detail::distanceDouble(first.back().position,
                                                       second.back().position)
                           <= separation)) {
                return NavigationReservationConflict{ReservationStatus::conflict,
                                                     secondRoutes.front().execution.identity,
                                                     initial ? now : horizon};
            }
        }
    return std::nullopt;
}
} // namespace rgn::coordination_detail
