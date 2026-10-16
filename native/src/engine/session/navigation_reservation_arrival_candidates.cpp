#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/motion/control/arrival_region_controller.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <optional>

namespace rgn::engine_detail {
ReservationRouteCandidateResult
arrivalReservationRouteCandidate(const ReservationRouteCandidateContext& context) {
    if (!motion_detail::supportsFixedGroundArrivalPlan(context.plan))
        return {};
    const auto result =
        proposeNavigationArrivalRegion(NavigationArrivalLayoutAlgorithm::tangentGrid,
                                       context.occupants,
                                       context.self,
                                       context.option,
                                       context.settings.maximumRoutes,
                                       context.margin);
    if (result.status == NavigationArrivalLayoutStatus::unavailable)
        return {PathStatus::noPath, std::nullopt, std::nullopt};
    if (!result.subset)
        return {};
    return {PathStatus::success,
            context.original,
            NavigationReservationDestination{result.subset->position, result.subset->tolerance}};
}
} // namespace rgn::engine_detail
