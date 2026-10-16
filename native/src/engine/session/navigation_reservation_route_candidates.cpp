#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

#include "rgn/engine/routing/navigation_reservation_route_catalog.h"
#include "rgn/motion/control/navigation_reservation_catalog.h"
#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/planning/core/query_options.h"

namespace rgn {
std::optional<QueryOptions>
makeReservationRouteCandidateQuery(const MotionPlan& plan,
                                   const QueryOptions& original,
                                   std::size_t candidate,
                                   const NavigationReservationRouteCatalogSettings& settings) {
    if (!settings.valid() || !original.valid() || candidate == 0
        || candidate >= settings.maximumRoutes)
        return std::nullopt;
    if (settings.algorithm == NavigationReservationRouteAlgorithm::spatialExclusion)
        return engine_detail::spatialReservationRouteCandidate(plan, original, candidate, settings);
    return std::nullopt;
}
} // namespace rgn

namespace rgn::engine_detail {
bool reservationArrivalSubsetFits(const NavigationReservationDestination& region,
                                  const NavigationReservationDestination& subset) noexcept {
    return planning_detail::arrivalSubsetFits({region.position, region.tolerance},
                                              {subset.position, subset.tolerance});
}

ReservationRouteCandidateResult
prepareReservationRouteCandidate(const ReservationRouteCandidateContext& context) {
    if (!context.settings.valid() || !context.original.valid()
        || context.self >= context.occupants.size() || !context.option
        || context.option >= context.settings.maximumRoutes)
        return {};
    static constexpr std::array entries{
        std::pair{NavigationReservationRouteAlgorithm::spatialExclusion,
                  static_cast<ReservationRouteStrategy>(&spatialReservationRouteCandidate)},
        std::pair{NavigationReservationRouteAlgorithm::arrivalSubregions,
                  &arrivalReservationRouteCandidate}};
    for (const auto& [algorithm, generate] : entries)
        if (algorithm == context.settings.algorithm)
            return generate(context);
    return {};
}
} // namespace rgn::engine_detail
