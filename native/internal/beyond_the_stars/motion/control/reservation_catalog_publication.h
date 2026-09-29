#pragma once

#include <beyond_the_stars/motion/control/navigation_reservation_catalog.h>
#include <beyond_the_stars/motion/control/reservation_candidate_view.h>

#include <functional>

namespace beyond_the_stars::motion_detail {
[[nodiscard]] NavigationReservationCatalogRecovery
publishCbsCatalogChecked(NavigationReservations& table,
                         std::span<const NavigationPreparedReservationCatalog> agents,
                         const NavigationReservationRecoverySettings& recovery,
                         const NavigationReservationCbsSettings& settings,
                         const QueryControl& control,
                         const std::function<PathStatus()>& beforePublication,
                         const std::function<PathStatus()>& admissionControl);
} // namespace beyond_the_stars::motion_detail
