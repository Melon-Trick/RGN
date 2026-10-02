#include <beyond_the_stars/engine/session/reservation_route_candidates.h>

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

#include "beyond_the_stars/engine/routing/navigation_reservation_route_catalog.h"
#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/planning/core/query_options.h"

namespace beyond_the_stars {
std::optional<QueryOptions>
makeReservationRouteCandidateQuery(const MotionPlan& plan,
                                   const QueryOptions& original,
                                   std::size_t candidate,
                                   const NavigationReservationRouteCatalogSettings& settings) {
    if (!settings.valid() || !original.valid() || candidate == 0
        || candidate >= settings.maximumRoutes)
        return std::nullopt;
    static constexpr std::array entries{
        std::pair{NavigationReservationRouteAlgorithm::spatialExclusion,
                  &engine_detail::spatialReservationRouteCandidate}};
    for (const auto& [algorithm, generate] : entries)
        if (algorithm == settings.algorithm)
            return generate(plan, original, candidate, settings);
    return std::nullopt;
}
} // namespace beyond_the_stars
