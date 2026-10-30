#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/axial_body_projection.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstdint>
#include <optional>

namespace rgn::avoidance_detail {
namespace {
bool projectsOn(const IntentObservation& body, std::uint8_t axis) {
    const auto& projection = body.axialProjection;
    return projection && projection->valid() && projection->axis == axis
           && projection->radius <= body.radius;
}
NavigationTimedPoint projected(NavigationTimedPoint point, std::uint8_t axis) {
    point.position = motion_detail::removeCoordinate(point.position, axis);
    return point;
}
} // namespace
std::optional<bool> certifyProjectedIntentSeparation(IntentPairChord first,
                                                     IntentPairChord second,
                                                     double roundingReserve,
                                                     const AvoidanceIntentSettings& settings,
                                                     AvoidanceIntentResult& result) {
    if (!first.body.axialProjection && !second.body.axialProjection)
        return false;
    // Canonical axis order makes the work independent of participant ordering.
    // Three is the structural dimension of the world-coordinate representation.
    for (std::uint8_t axis = 0; axis < 3; ++axis) {
        const bool useFirst = projectsOn(first.body, axis);
        const bool useSecond = projectsOn(second.body, axis);
        if (!useFirst && !useSecond)
            continue;
        if (intent_admission_detail::interruption(settings, result))
            return {};
        if (result.pairChecks == settings.maximumPairChecks) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return {};
        }
        ++result.pairChecks;
        const double radius =
            double(useFirst ? first.body.axialProjection->radius : first.body.radius)
            + double(useSecond ? second.body.axialProjection->radius : second.body.radius)
            + roundingReserve;
        if (!coordination_detail::firstConflict(projected(first.from, axis),
                                                projected(first.to, axis),
                                                projected(second.from, axis),
                                                projected(second.to, axis),
                                                radius))
            return true;
    }
    return false;
}
} // namespace rgn::avoidance_detail
