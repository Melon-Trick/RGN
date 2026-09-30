#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_collision.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/planning/coordination/continuous_reservation_collision.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>

namespace beyond_the_stars::avoidance_detail {
bool certifyIntentPair(const IntentForecast& a,
                       const IntentForecast& b,
                       float timeStep,
                       const AvoidanceIntentSettings& settings,
                       AvoidanceIntentResult& result) {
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
            a.points[x - 1],
            nextA,
            b.points[y - 1],
            nextB,
            static_cast<double>(a.observation.radius) + static_cast<double>(b.observation.radius));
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
