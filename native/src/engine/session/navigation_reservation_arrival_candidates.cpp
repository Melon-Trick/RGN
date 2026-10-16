#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <optional>

namespace rgn::engine_detail {
namespace {
bool supported(const MotionPlan& plan) {
    if (plan.segmentCount() != 1 || plan.departure(0) || !plan.constraint()
        || plan.constraint()->stamp().domain != navigation_domains::ground)
        return false;
    return std::ranges::all_of(plan.path().points,
                               [](const auto& point) { return !point.referenceFrame; });
}
} // namespace
ReservationRouteCandidateResult
arrivalReservationRouteCandidate(const ReservationRouteCandidateContext& context) {
    if (!supported(context.plan))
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
