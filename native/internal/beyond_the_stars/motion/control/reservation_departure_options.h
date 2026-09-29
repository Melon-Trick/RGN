#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>

#include <compare>
#include <cstddef>
#include <span>

namespace beyond_the_stars::motion_detail {
struct ReservationDepartureOption {
    std::size_t route{}, tick{};
    auto operator<=>(const ReservationDepartureOption&) const = default;
};

/// A stable physical objective. The penultimate knot starts certified final rest, while the
/// final knot only describes goal occupancy. The shared collision horizon is not travel cost.
[[nodiscard]] inline double
reservationArrival(std::span<const NavigationPreparedReservation> routes,
                   ReservationDepartureOption option,
                   double quantum) {
    const auto& points = routes[option.route].schedule.points;
    return points[points.size() - 2].seconds + static_cast<double>(option.tick) * quantum;
}

/// Canonical low-level order for monotone exclusions. A branch discards the conflicted option
/// and all options already considered before it; every finite combination remains reachable
/// through the common CBS frontier. Options are generated lazily, without routes*delay storage.
[[nodiscard]] inline bool
reservationOptionBefore(std::span<const NavigationPreparedReservation> routes,
                        ReservationDepartureOption first,
                        ReservationDepartureOption second,
                        double quantum) {
    const auto a = reservationArrival(routes, first, quantum);
    const auto b = reservationArrival(routes, second, quantum);
    return a != b ? a < b : first < second;
}
} // namespace beyond_the_stars::motion_detail
