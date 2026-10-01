#include <beyond_the_stars/motion/avoidance/intents/intent_admission_policy.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/stopping_arrival.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/controller_intent_access.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/velocity_envelope.h>
#include <beyond_the_stars/motion/control/velocity_intent.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <optional>
#include <span>
namespace beyond_the_stars::avoidance_detail {
namespace {
using motion_detail::ControllerIntentAccess;
std::optional<Vec3> destination(const MovementController* controller) {
    if (!controller || ControllerIntentAccess::arrivalRadius(*controller) <= 0)
        return {};
    const auto* plan = controller->motionPlan();
    if (!plan || plan->path().empty())
        return {};
    return plan->path().points.back().position;
}
bool waitingOutside(const IntentForecast& other, const MovementController* source, Vec3 goal) {
    return source && !other.braking && destination(source) == goal
           && distance(other.observation.state.position, goal)
                  > ControllerIntentAccess::arrivalRadius(*source);
}
std::optional<Vec3> inwardCommand(const IntentForecast& actor,
                                  const MovementController& source,
                                  Vec3 goal,
                                  float step) {
    const auto desired =
        (goal - actor.observation.state.position).normalized(0) * source.agent().maximumSpeed;
    auto command = motion_detail::shapeVelocityIntent(
        source.agent(), actor.observation.state, desired, step, 0, true, false);
    if (!motion_detail::enforceVelocityEnvelope(
            source.agent(), actor.observation.state, step, command))
        return {};
    return command.desiredVelocity;
}
} // namespace
bool requiresStoppingArrival(std::span<const AvoidanceMotionIntent> sources) {
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto goal = destination(sources[i].controller);
        if (!goal || sources[i].controller->isBraking())
            continue;
        for (std::size_t j = 0; j < i; ++j)
            if (destination(sources[j].controller) == goal && !sources[j].controller->isBraking())
                return true;
    }
    return false;
}
std::optional<Vec3> stoppingArrivalCommand(const IntentForecast& actor,
                                           const MovementController& source,
                                           MotionIntentCache& cache,
                                           std::span<const AvoidanceMotionIntent> sources,
                                           const AvoidanceIntentSettings& settings,
                                           AvoidanceIntentResult& result) {
    const auto goal = destination(&source);
    const auto& state = actor.observation.state;
    if (!goal || actor.braking || (state.velocity == Vec3{} && state.acceleration == Vec3{})
        || distance(state.position, *goal) > ControllerIntentAccess::arrivalRadius(source)
        || !ControllerIntentAccess::arrivalPrefixConsumed(source, state.position))
        return {};
    for (std::size_t j = 0; j < cache.actors.size(); ++j) {
        if (intent_admission_detail::interruption(settings, result))
            return {};
        if (result.pairChecks == settings.maximumPairChecks) {
            result.status = AvoidanceIntentStatus::budgetExhausted;
            result.forecastStatus = PathStatus::budgetExceeded;
            return {};
        }
        ++result.pairChecks;
        if (cache.actors[j].id != actor.id
            && waitingOutside(cache.actors[j], sources[j].controller, *goal))
            return inwardCommand(actor, source, *goal, cache.timeStep);
    }
    return {};
}
} // namespace beyond_the_stars::avoidance_detail
