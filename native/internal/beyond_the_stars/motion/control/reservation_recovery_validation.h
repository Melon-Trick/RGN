#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>

#include <functional>

namespace beyond_the_stars::motion_detail {
/// Runs the owner's generation/cancellation check after all preview callbacks, before admission.
/// The owner serializes world publication for the entire operation. The callback must not mutate
/// the table; a refusal preserves its previous contents and every live controller.
[[nodiscard]] NavigationReservationRecovery
recoverMotionReservationsChecked(NavigationReservations& table,
                                 std::span<const NavigationReservationRecoveryAgent> agents,
                                 const NavigationReservationRecoverySettings& settings,
                                 const std::function<PathStatus()>& beforePublication);
} // namespace beyond_the_stars::motion_detail
