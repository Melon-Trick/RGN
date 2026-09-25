#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>

#include <functional>

namespace beyond_the_stars::motion_detail {
[[nodiscard]] inline PathStatus reservationPathStatus(ReservationStatus status) noexcept {
    switch (status) {
        case ReservationStatus::success:
            return PathStatus::success;
        case ReservationStatus::conflict:
            return PathStatus::noPath;
        case ReservationStatus::stale:
            return PathStatus::staleVolume;
        case ReservationStatus::budgetExceeded:
            return PathStatus::budgetExceeded;
        case ReservationStatus::invalidRequest:
            return PathStatus::invalidRequest;
    }
    return PathStatus::invalidRequest;
}
/// Runs the owner's generation/cancellation check after all preview callbacks, before admission.
/// The owner serializes world publication for the entire operation. The callback must not mutate
/// the table; a refusal preserves its previous contents and every live controller.
/// admissionControl may only inspect cancellation flags/clock; called under the table lock,
/// between priority candidates and before committing. It must not call providers or the table.
[[nodiscard]] NavigationReservationRecovery
recoverMotionReservationsChecked(NavigationReservations& table,
                                 std::span<const NavigationReservationRecoveryAgent> agents,
                                 const NavigationReservationRecoverySettings& settings,
                                 const std::function<PathStatus()>& beforePublication,
                                 const std::function<PathStatus()>& admissionControl);
} // namespace beyond_the_stars::motion_detail
