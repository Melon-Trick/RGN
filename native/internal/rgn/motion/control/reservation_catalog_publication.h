#pragma once

#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/reservation_candidate_view.h>

#include <functional>

namespace rgn::motion_detail {
[[nodiscard]] NavigationReservationCatalogRecovery
publishCbsCatalogChecked(NavigationReservations& table,
                         std::span<const NavigationPreparedReservationCatalog> agents,
                         const NavigationReservationRecoverySettings& recovery,
                         const NavigationReservationCbsSettings& settings,
                         const QueryControl& control,
                         const std::function<PathStatus()>& beforePublication,
                         const std::function<PathStatus()>& admissionControl);
} // namespace rgn::motion_detail
