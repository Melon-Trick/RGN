#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>

#include <optional>

namespace beyond_the_stars::motion_detail {
/// Geometric/temporal wait eligibility, independent of how the host keeps the body still.
[[nodiscard]] std::optional<MovementCommand>
stationaryReservationWait(const MovementController& controller,
                          const NavigationReservationExecution& execution,
                          const MovementState& state,
                          float deltaTime,
                          double seconds);
} // namespace beyond_the_stars::motion_detail
