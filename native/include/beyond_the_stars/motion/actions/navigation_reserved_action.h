#pragma once
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>

namespace beyond_the_stars {
struct NavigationReservedAction {
    std::optional<NavigationActionStep> step;
    NavigationReservationConflict reservation{ReservationStatus::invalidRequest};
};
/// Proposes the same tick as buildActionSchedule, then checks the observed-to-proposed
/// displacement against the reservation. No clock, callback lifecycle or body is mutated.
/// On refusal there is no executable step. The host must preserve physical occupancy and
/// recover; it cannot stop an airborne body by withholding an actuator command.
/// This certifies the enclosing sphere's linear tick, not unsampled curvature, terrain,
/// contact, actuator limits or link capacity. Delayed departure is handled before playback.
[[nodiscard]] NavigationReservedAction
executeReservedAction(const NavigationActionTrajectory& trajectory,
                      float elapsedSeconds,
                      const NavigationReservationExecution& execution,
                      const MovementState& observed,
                      float deltaTime);
} // namespace beyond_the_stars
