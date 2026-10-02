#pragma once

#include <rgn/engine/routing/navigation_reservation_route_catalog.h>
#include <rgn/engine/session/reservation_spatial_candidate.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>

namespace rgn::engine_detail {
using ReservationRouteCandidate =
    std::optional<QueryOptions> (*)(const MotionPlan&,
                                    const QueryOptions&,
                                    std::size_t,
                                    const NavigationReservationRouteCatalogSettings&);

[[nodiscard]] std::optional<QueryOptions>
spatialReservationRouteCandidate(const MotionPlan& plan,
                                 const QueryOptions& original,
                                 std::size_t candidate,
                                 const NavigationReservationRouteCatalogSettings& settings);

} // namespace rgn::engine_detail
