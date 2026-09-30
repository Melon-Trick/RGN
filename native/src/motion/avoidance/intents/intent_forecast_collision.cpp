#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_collision.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/constraints/separation_rounding.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>

namespace beyond_the_stars::avoidance_detail {
namespace {
IntentForecastBounds forecastBounds(const IntentForecast& actor) {
    IntentForecastBounds bounds{actor.points.front().position, actor.points.front().position, 1.F};
    for (const auto& point : actor.points) {
        bounds.minimum = {std::min(bounds.minimum.x, point.position.x),
                          std::min(bounds.minimum.y, point.position.y),
                          std::min(bounds.minimum.z, point.position.z)};
        bounds.maximum = {std::max(bounds.maximum.x, point.position.x),
                          std::max(bounds.maximum.y, point.position.y),
                          std::max(bounds.maximum.z, point.position.z)};
        bounds.magnitude = std::max(bounds.magnitude, point.position.length());
    }
    return bounds;
}
bool separateBounds(const IntentForecastBounds& first,
                    const IntentForecastBounds& second,
                    double radius) {
    return double(first.minimum.x) - double(second.maximum.x) > radius
           || double(second.minimum.x) - double(first.maximum.x) > radius
           || double(first.minimum.y) - double(second.maximum.y) > radius
           || double(second.minimum.y) - double(first.maximum.y) > radius
           || double(first.minimum.z) - double(second.maximum.z) > radius
           || double(second.minimum.z) - double(first.maximum.z) > radius;
}
} // namespace
void sealIntentBounds(IntentForecast& actor) {
    actor.bounds = forecastBounds(actor);
}
bool certifyIntentPair(const IntentForecast& a,
                       const IntentForecast& b,
                       float timeStep,
                       const AvoidanceIntentSettings& settings,
                       AvoidanceIntentResult& result) {
    if (intent_admission_detail::interruption(settings, result))
        return false;
    const auto first = a.bounds ? *a.bounds : forecastBounds(a);
    const auto second = b.bounds ? *b.bounds : forecastBounds(b);
    // Leave the audit's world-coordinate reserve plus a second reserve for
    // forecast/observed float integration. Broad and narrow phases use one radius.
    const double radius =
        double(a.observation.radius) + double(b.observation.radius)
        + 2. * double(motion_detail::separationRoundingMargin(first.magnitude, second.magnitude));
    if (a.bounds && b.bounds && separateBounds(first, second, radius)) {
        if (result.pairChecks == settings.maximumPairChecks) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return false;
        }
        ++result.pairChecks;
        return true;
    }
    // Beyond this point both actors are stationary, so extending their common
    // horizon for later actors cannot introduce another conflict for this pair.
    const auto end = std::max({2. * static_cast<double>(timeStep),
                               a.points.back().seconds + static_cast<double>(timeStep),
                               b.points.back().seconds + static_cast<double>(timeStep)});
    std::size_t x = 1, y = 1;
    while (x <= a.points.size() && y <= b.points.size()) {
        if (intent_admission_detail::interruption(settings, result))
            return false;
        if (result.pairChecks == settings.maximumPairChecks) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return false;
        }
        const auto nextA =
            x < a.points.size() ? a.points[x] : NavigationTimedPoint{a.points.back().position, end};
        const auto nextB =
            y < b.points.size() ? b.points[y] : NavigationTimedPoint{b.points.back().position, end};
        ++result.pairChecks;
        const auto conflict = coordination_detail::firstConflict(
            a.points[x - 1], nextA, b.points[y - 1], nextB, radius);
        if (conflict) {
            result.status = AvoidanceIntentStatus::conflict;
            result.agent = a.id;
            result.otherAgent = b.id;
            result.conflictSeconds = *conflict;
            return false;
        }
        if (nextA.seconds <= nextB.seconds)
            ++x;
        if (nextB.seconds <= nextA.seconds)
            ++y;
    }
    return true;
}
} // namespace beyond_the_stars::avoidance_detail
