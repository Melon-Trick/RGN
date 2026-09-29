#pragma once

#include <beyond_the_stars/motion/control/reservation_candidate_view.h>

#include <functional>

namespace beyond_the_stars::coordination_detail {
/// Physical adapter's read-only transaction access. Planning retains only an opaque friend;
/// its shared frontier and reservation contracts do not depend on movement controllers.
class ReservationCbsScheduler final {
public:
    [[nodiscard]] static NavigationReservationRecovery
    preview(const NavigationReservations& table,
            motion_detail::ReservationCandidateView agents,
            std::vector<std::size_t>* selectedRoutes,
            NavigationReservationCbsMetrics& metrics,
            const NavigationReservationRecoverySettings& recovery,
            const NavigationReservationCbsSettings& settings,
            const QueryControl& control,
            const std::function<PathStatus()>& admissionControl);
};
} // namespace beyond_the_stars::coordination_detail
