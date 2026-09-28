#pragma once

#include <beyond_the_stars/motion/control/navigation_cbs_reservations.h>

#include <functional>

namespace beyond_the_stars::coordination_detail {
/// Physical adapter's read-only transaction access. Planning retains only an opaque friend;
/// its shared frontier and reservation contracts do not depend on movement controllers.
class ReservationCbsScheduler final {
public:
    [[nodiscard]] static NavigationReservationRecovery
    preview(const NavigationReservations& table,
            std::span<const NavigationPreparedReservation> agents,
            const NavigationReservationRecoverySettings& recovery,
            const NavigationReservationCbsSettings& settings,
            const QueryControl& control,
            const std::function<PathStatus()>& admissionControl);
};
} // namespace beyond_the_stars::coordination_detail
