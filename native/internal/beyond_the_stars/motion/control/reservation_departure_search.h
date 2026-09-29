#pragma once

#include <beyond_the_stars/motion/control/reservation_departure_options.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace beyond_the_stars::motion_detail {
/// Common low-level enumeration for a single immutable forecast or a finite route catalog.
/// accept checks the candidate against unchanged third-party occupancy. Inter-agent conflicts
/// and high-level branching remain in the existing scheduler, outside this input adapter.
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
    std::optional<ReservationDepartureOption> best;
    for (std::size_t route = 0; route < routes.size(); ++route) {
        if (selectedRoute && *selectedRoute != route)
            continue;
        const auto& candidate = routes[route];
        const bool canWait = recovery.delayDeparture && !recovery.braking && candidate.canWait
                             && candidate.observed.velocity == Vec3{}
                             && candidate.observed.acceleration == Vec3{};
        const auto maximum = canWait ? delaySteps : 0;
        std::size_t first{};
        if (after) {
            const double threshold = reservationArrival(routes, *after, quantum);
            const double base = reservationArrival(routes, {route, 0}, quantum);
            const double difference = (threshold - base) / quantum;
            // Start one tick below the floating quotient and compare the actual objective
            // below; this avoids rounding an admissible equal-time route out of the catalog.
            if (std::isfinite(difference) && difference > 1) {
                const double seed = std::floor(difference) - 1;
                if (seed > static_cast<double>(maximum)
                    || seed >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
                    continue;
                first = static_cast<std::size_t>(seed);
                if (first > maximum)
                    continue;
            }
        }
        for (auto tick = first;; ++tick) {
            expand();
            const ReservationDepartureOption option{route, tick};
            if (best && !reservationOptionBefore(routes, option, *best, quantum))
                break;
            if (!after || reservationOptionBefore(routes, *after, option, quantum)) {
                if (accept(option)) {
                    best = option;
                    break;
                }
            }
            if (tick == maximum)
                break;
        }
    }
    return best;
}
} // namespace beyond_the_stars::motion_detail
