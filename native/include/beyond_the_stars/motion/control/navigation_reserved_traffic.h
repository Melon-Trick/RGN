#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

namespace beyond_the_stars {
struct NavigationReservedTrafficAgent {
    const MovementController* current{};
    const MovementController* candidate{};
    NavigationReservationExecution execution;
    MovementState observed;
    std::optional<NavigationDrivenForecast> dynamics = std::nullopt;
};
struct NavigationReservedTrafficResult {
    NavigationTrafficResult traffic;
    NavigationReservationRecovery current;
    NavigationReservationRecovery candidate;
};
/// Pure group comparison, including bounded departure delays and third-party reservations.
/// Both alternatives are rescheduled from the same observations, table snapshot and traffic
/// capture. Scores sum physical arrival seconds and traffic costs across the group. Goal holds
/// preserve occupancy but do not inflate arrival time. A null pair holds an already resting body.
/// Recovery and traffic fixed steps must agree; both forecast-step quotas are enforced.
/// This does not publish either alternative, even when decision is replaced. Consumers must
/// recheck source generations and atomically admit the exact candidate schedules before switching.
/// Continuous kinematic or stateless driven routes; no actions or observation-only execution.
[[nodiscard]] NavigationReservedTrafficResult
compareReservedTraffic(const NavigationReservations& table,
                       std::span<const NavigationReservedTrafficAgent> agents,
                       const NavigationQueryPolicy& traffic,
                       const NavigationTrafficSettings& settings,
                       const NavigationReservationRecoverySettings& recovery,
                       const QueryControl& control = {});
/// Host-prepared alternatives. Both observations, bodies and destinations must match.
/// Each provenance array contains exactly one stamp per forecast edge, including final hold.
/// The host certifies terrain/action physics; this service only scores and schedules occupancy.
struct NavigationPreparedTrafficAgent {
    NavigationPreparedReservation current, candidate;
    std::vector<TrajectoryConstraintStamp> currentStamps, candidateStamps;
    float maximumSpeed{};
    Vec3 currentDestination{}, candidateDestination{};
};
/// Pure comparison with the same admission, budgets and gain rule as compareReservedTraffic.
/// Forecasts include the requested goal hold and start at the table clock. No live table write.
/// Steps count actual forecast work; cancellation is checked before admission and during scoring.
[[nodiscard]] NavigationReservedTrafficResult
comparePreparedReservedTraffic(const NavigationReservations& table,
                               std::span<const NavigationPreparedTrafficAgent> agents,
                               const NavigationQueryPolicy& traffic,
                               const NavigationTrafficSettings& settings,
                               const NavigationReservationRecoverySettings& recovery,
                               const QueryControl& control = {});
} // namespace beyond_the_stars
