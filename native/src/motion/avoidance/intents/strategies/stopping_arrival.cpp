#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_arrival.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/velocity_envelope.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/following/arrival_speed.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cstddef>
#include <optional>
#include <span>
namespace rgn::avoidance_detail {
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
// Borrow valid explicit final-region controllers. The navigation-clearance envelopes
// bound potential terminal interaction only; the common forecast still certifies bodies.
bool arrivalNeighborhoodsTouch(const MovementController& a,
                               Vec3 goalA,
                               const MovementController& b,
                               Vec3 goalB) {
    if (goalA == goalB)
        return true;
    const double reach = static_cast<double>(ControllerIntentAccess::arrivalRadius(a))
                         + static_cast<double>(a.agent().radius)
                         + static_cast<double>(ControllerIntentAccess::arrivalRadius(b))
                         + static_cast<double>(b.agent().radius);
    const double x = static_cast<double>(goalA.x) - static_cast<double>(goalB.x);
    const double y = static_cast<double>(goalA.y) - static_cast<double>(goalB.y);
    const double z = static_cast<double>(goalA.z) - static_cast<double>(goalB.z);
    return x * x + y * y + z * z <= reach * reach;
}
std::optional<Vec3> waitingDestination(const IntentForecast& other,
                                       const MovementController* source,
                                       const MovementController& self,
                                       Vec3 goal) {
    const auto otherGoal = destination(source);
    if (otherGoal && !other.braking && arrivalNeighborhoodsTouch(self, goal, *source, *otherGoal)
        && distance(other.observation.state.position, *otherGoal)
               > ControllerIntentAccess::arrivalRadius(*source))
        return otherGoal;
    return {};
}
std::optional<Vec3> inwardCommand(const IntentForecast& actor,
                                  const MovementController& source,
                                  Vec3 goal,
                                  Vec3 waitingGoal,
                                  float step) {
    const bool distinct = goal != waitingGoal;
    auto desired =
        (goal - actor.observation.state.position).normalized(0) * source.agent().maximumSpeed;
    // A shared region keeps its existing clearance proposal. For distinct regions,
    // approach the owning endpoint instead of crossing it at the full clearance speed.
    if (distinct)
        desired =
            desired
            * motion_detail::arrivalSpeedScale(distance(goal, actor.observation.state.position),
                                               ControllerIntentAccess::slowdownDistance(source));
    auto command = motion_detail::shapeVelocityIntent(source.agent(),
                                                      actor.observation.state,
                                                      desired,
                                                      step,
                                                      0,
                                                      true,
                                                      distinct && desired == Vec3{});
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
    if (!goal || actor.braking || source.agent().moveOnlyInFacingDirection
        || (state.velocity == Vec3{} && state.acceleration == Vec3{})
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
        if (cache.actors[j].id == actor.id)
            continue;
        if (const auto waiting =
                waitingDestination(cache.actors[j], sources[j].controller, source, *goal))
            return inwardCommand(actor, source, *goal, *waiting, cache.timeStep);
    }
    return {};
}
} // namespace rgn::avoidance_detail
