#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/intent_forecast_collision.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/separation_rounding.h>
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/linear_separation.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cstddef>

namespace rgn::avoidance_detail {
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
    return coordination_detail::separatedAxisIntervals(double(first.minimum.x),
                                                       double(first.maximum.x),
                                                       double(second.minimum.x),
                                                       double(second.maximum.x),
                                                       radius)
           || coordination_detail::separatedAxisIntervals(double(first.minimum.y),
                                                          double(first.maximum.y),
                                                          double(second.minimum.y),
                                                          double(second.maximum.y),
                                                          radius)
           || coordination_detail::separatedAxisIntervals(double(first.minimum.z),
                                                          double(first.maximum.z),
                                                          double(second.minimum.z),
                                                          double(second.maximum.z),
                                                          radius);
}
/// Certifies one borrowed time interval and its immutable body envelopes. Charges
/// each oracle call before evaluation, preserving interruptions and the original
/// sphere witness on an uncertified projection. The caller supplies actor IDs.
bool certifyInterval(IntentPairChord first,
                     IntentPairChord second,
                     double sphereRadius,
                     double roundingReserve,
                     const AvoidanceIntentSettings& settings,
                     AvoidanceIntentResult& result) {
    if (intent_admission_detail::interruption(settings, result))
        return false;
    if (result.pairChecks == settings.maximumPairChecks) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
        return false;
    }
    ++result.pairChecks;
    const auto conflict = coordination_detail::firstConflict(
        first.from, first.to, second.from, second.to, sphereRadius);
    if (!conflict)
        return true;
    const auto separated =
        certifyProjectedIntentSeparation(first, second, roundingReserve, settings, result);
    if (!separated)
        return false;
    if (*separated)
        return true;
    result.status = AvoidanceIntentStatus::conflict;
    result.conflictSeconds = *conflict;
    return false;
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
    // forecast/observed float integration. Sphere phases share the enclosing radius;
    // tighter projection evidence preserves this same world-coordinate reserve.
    const double reserve =
        2. * double(motion_detail::separationRoundingMargin(first.magnitude, second.magnitude));
    const double radius = double(a.observation.radius) + double(b.observation.radius) + reserve;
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
        const auto nextA =
            x < a.points.size() ? a.points[x] : NavigationTimedPoint{a.points.back().position, end};
        const auto nextB =
            y < b.points.size() ? b.points[y] : NavigationTimedPoint{b.points.back().position, end};
        if (!certifyInterval({a.points[x - 1], nextA, a.observation},
                             {b.points[y - 1], nextB, b.observation},
                             radius,
                             reserve,
                             settings,
                             result)) {
            if (result.status == AvoidanceIntentStatus::conflict) {
                result.agent = a.id;
                result.otherAgent = b.id;
            }
            return false;
        }
        if (nextA.seconds <= nextB.seconds)
            ++x;
        if (nextB.seconds <= nextA.seconds)
            ++y;
    }
    return true;
}
} // namespace rgn::avoidance_detail
