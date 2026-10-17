#include <rgn/motion/avoidance/intents/intent_preparation.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_detour.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/velocity_envelope.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

namespace rgn::avoidance_detail {
namespace {
bool exactRest(const MovementState& state) {
    return state.velocity == Vec3{} && state.acceleration == Vec3{};
}
bool validRefinement(float scale, const MovementState& state) {
    return std::isfinite(scale) && scale > 0 && scale <= 1 && (scale == 1 || exactRest(state));
}
bool refineCommand(MovementCommand& command,
                   const MovementController& source,
                   const MovementState& state,
                   float step,
                   float scale) {
    if (scale == 1)
        return true;
    // Zero velocity/acceleration is a feasible anchor only at exact rest.
    // Refine the preference, then recheck the unchanged public envelope and
    // common float integrator. Scaling/integration add O(1) arithmetic/storage;
    // total cost is O(1+E), with E the envelope check and any bounded projection/
    // float-lattice repair. Its current three-ball call uses fixed stack storage.
    // Controller capture/follow/reentry keep their separate costs and charges;
    // this is not an O(1) claim for the whole proposal. A rounded-away displacement
    // is never progress.
    command.desiredVelocity *= scale;
    return motion_detail::enforceVelocityEnvelope(source.agent(), state, step, command)
           && integrateKinematicPosition(state.position, command.desiredVelocity, step)
                  != state.position;
}
} // namespace
StoppingDetourProposal stoppingDetourCommand(IntentForecast& candidate,
                                             const IntentForecast& actor,
                                             const MovementController& source,
                                             MotionIntentCache& cache,
                                             std::size_t alternative,
                                             const AvoidanceIntentSettings& settings,
                                             AvoidanceIntentResult& result,
                                             float velocityScale) {
    constexpr std::array turns{1.F, 2.F, 3.F, -1.F, -2.F, -3.F};
    static_assert(turns.size() == stoppingDetourProposalCount);
    if (!validRefinement(velocityScale, actor.observation.state))
        return {};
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
    if (!refineCommand(command, source, actor.observation.state, cache.timeStep, velocityScale))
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
        return {std::nullopt, exactRest(actor.observation.state)};
    return {command.desiredVelocity, exactRest(actor.observation.state)};
}
} // namespace rgn::avoidance_detail
