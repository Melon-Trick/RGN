#pragma once

#include <beyond_the_stars/motion/control/navigation_reserved_traffic.h>
#include <beyond_the_stars/motion/control/reservation_recovery_validation.h>

namespace beyond_the_stars::motion_detail {
/// Owner adapter for a complete physical route. The predictor captures provenance for its
/// returned knots; score receives those knots after the shared scheduler may delay departure.
/// Neither callback may advance live movement or change the source table/world.
struct TrafficForecast {
    RecoveryForecast motion;
    Vec3 destination;
    std::function<PathStatus(std::span<const NavigationTimedPoint>,
                             const NavigationQueryPolicy&,
                             const QueryControl&,
                             double&)>
        score;
};

[[nodiscard]] NavigationReservedTrafficResult
compareReservedTrafficChecked(const NavigationReservations& table,
                              std::span<const NavigationReservedTrafficAgent> agents,
                              const NavigationQueryPolicy& traffic,
                              const NavigationTrafficSettings& settings,
                              const NavigationReservationRecoverySettings& recovery,
                              const QueryControl& control,
                              std::span<const TrafficForecast> current,
                              std::span<const TrafficForecast> candidate);
} // namespace beyond_the_stars::motion_detail
