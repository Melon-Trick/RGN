#pragma once

#include <rgn/motion/control/navigation_reservation_execution.h>

#include <optional>

namespace rgn::motion_detail {
/// Geometric/temporal wait eligibility, independent of how the host keeps the body still.
[[nodiscard]] std::optional<MovementCommand>
stationaryReservationWait(const MovementController& controller,
                          const NavigationReservationExecution& execution,
                          const MovementState& state,
                          float deltaTime,
                          double seconds);
} // namespace rgn::motion_detail
