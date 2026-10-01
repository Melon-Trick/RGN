#include <beyond_the_stars/motion/avoidance/intents/intent_preparation.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/stopping_detour.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/controller_intent_access.h>
#include <beyond_the_stars/motion/control/velocity_envelope.h>
#include <beyond_the_stars/motion/control/velocity_intent.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace beyond_the_stars::avoidance_detail {
std::optional<Vec3> stoppingDetourCommand(IntentForecast& candidate,
                                          const IntentForecast& actor,
                                          const MovementController& source,
                                          MotionIntentCache& cache,
                                          std::size_t alternative,
                                          const AvoidanceIntentSettings& settings,
                                          AvoidanceIntentResult& result) {
    constexpr std::array turns{1.F, 2.F, 3.F, -1.F, -2.F, -3.F};
    static_assert(turns.size() == stoppingDetourProposalCount);
    if (actor.braking || source.agent().moveOnlyInFacingDirection || alternative >= turns.size()
        || !captureIntentController(candidate, cache, source))
        return {};
    // The source may be a private baseline snapshot already set to braking.
    // Only this optional copy resumes tracking; explicit host braking is preserved.
    candidate.snapshot->braking(false);
    const auto intent = motion_detail::ControllerIntentAccess::follow(
        *candidate.snapshot, actor.observation.state, cache.timeStep, false);
    if (!intent.valid || intent.desiredVelocity == Vec3{})
        return {};
    const auto forward = intent.desiredVelocity.normalized(0);
    const auto side = cross(forward, actor.observation.state.up).normalized(0);
    if (side == Vec3{})
        return {};
    const float turn = turns[alternative];
    const auto desired = ((std::abs(turn) == 3.F ? Vec3{} : forward) + side * turn).normalized(0)
                         * source.agent().maximumSpeed;
    auto command = motion_detail::shapeVelocityIntent(
        source.agent(), actor.observation.state, desired, cache.timeStep, 0, true, false);
    if (!motion_detail::enforceVelocityEnvelope(
            source.agent(), actor.observation.state, cache.timeStep, command))
        return {};
    auto next = actor.observation.state;
    next.position += command.desiredVelocity * cache.timeStep;
    next.velocity = command.desiredVelocity;
    next.acceleration = (next.velocity - actor.observation.state.velocity) / cache.timeStep;
    // A safe first displacement must also leave a valid route-following command.
    // Otherwise the next frame could be stranded at an invisible corridor corner.
    if (result.forecastSteps == settings.maximumForecastSteps) {
        result.status = AvoidanceIntentStatus::budgetExhausted;
        result.forecastStatus = PathStatus::budgetExceeded;
        return {};
    }
    ++result.forecastSteps;
    if (!motion_detail::ControllerIntentAccess::step(*candidate.snapshot, next, cache.timeStep)
             .valid)
        return {};
    return command.desiredVelocity;
}
} // namespace beyond_the_stars::avoidance_detail
