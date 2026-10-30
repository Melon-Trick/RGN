#pragma once

#include <rgn/motion/control/reservation/forecast_view.h>

#include <compare>
#include <cstddef>
#include <span>

namespace rgn::motion_detail {
struct ReservationDepartureOption {
    std::size_t route{}, tick{};
    auto operator<=>(const ReservationDepartureOption&) const = default;
};

// Physical hold capability of an admitted forecast, independent of group policy.
// Preserve exact zero velocity/acceleration; no tolerance or braking inference.
[[nodiscard]] inline bool
reservationCanHoldDeparture(const ReservationPreparedReadView& candidate) noexcept {
    return candidate.canWait && candidate.observed.velocity == Vec3{}
           && candidate.observed.acceleration == Vec3{};
}

// Individual delayed-departure admission. The priority scheduler keeps its
// collective rule but shares the same physical hold capability.
[[nodiscard]] inline bool
reservationCanDelay(const ReservationPreparedReadView& candidate,
                    const NavigationReservationRecoverySettings& recovery) noexcept {
    return recovery.delayDeparture && !recovery.braking && reservationCanHoldDeparture(candidate);
}

/// A stable physical objective. The penultimate knot starts certified final rest, while the
/// final knot only describes goal occupancy. The shared collision horizon is not travel cost.
[[nodiscard]] inline double reservationArrival(ReservationRouteReadView routes,
                                               ReservationDepartureOption option,
                                               double quantum) {
    const auto points = routes[option.route].schedule.points;
    return points[points.size() - 2].seconds + static_cast<double>(option.tick) * quantum;
}

/// Canonical low-level order for monotone exclusions. A branch discards the conflicted option
/// and all options already considered before it; every finite combination remains reachable
/// through the common CBS frontier. Options are generated lazily, without routes*delay storage.
[[nodiscard]] inline bool reservationOptionBefore(ReservationRouteReadView routes,
                                                  ReservationDepartureOption first,
                                                  ReservationDepartureOption second,
                                                  double quantum) {
    const auto a = reservationArrival(routes, first, quantum);
    const auto b = reservationArrival(routes, second, quantum);
    return a != b ? a < b : first < second;
}
} // namespace rgn::motion_detail
