#include "physical_arrival_tests.h"

#include <rgn/motion/avoidance/intents/intent_forecast_strategy.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/stopping_arrival.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>

#include "physical_intent_fixture.h"
using namespace physical_intent_test;
namespace {
struct ArrivalFixture {
    Fixture base;
    MovementController controller{base.profile, MovementControllerSettings{}.arrivalRadius(1)};
    MovementController other{base.profile, MovementControllerSettings{}.arrivalRadius(1)};
    AvoidanceIntentSettings settings;
    MotionIntentCache cache{settings, 1.F / 60.F};
    std::array<AvoidanceMotionIntent, 2> sources{{{1, &controller, 1}, {2, &other, 1}}};
    ArrivalFixture() {
        require(controller.setMotionPlan(requiredMotionPlan(base.controller))
                    && other.setMotionPlan(requiredMotionPlan(base.controller)),
                "arrival plans");
        cache.actors.reserve(2);
        for (std::size_t i = 0; i < 2; ++i) {
            auto& actor = cache.actors.emplace_back(&cache.resource);
            actor.id = i + 1;
            actor.revision = sources[i].revision;
            actor.plan = requiredMotionPlan(controller).sharedPath();
            actor.observation = base.runtime.agents[0];
            actor.observation.index = i;
        }
        auto& observed = cache.actors[0].observation;
        observed.state.position = {2.1F, 0, 0};
        observed.state.velocity = {.5F, 0, 0};
        const auto command = controller.update(observed.state, cache.timeStep);
        require(command.valid && command.reachedPathEnd, "entered explicit final region");
        observed.preferred = command.desiredVelocity;
    }
    std::optional<Vec3> propose(AvoidanceIntentResult& result) {
        return stoppingArrivalCommand(
            cache.actors[0], controller, cache, sources, settings, result);
    }
};
void arrivalProposal() {
    ArrivalFixture f;
    require(intentForecastRequired(AvoidanceForecastAlgorithm::stopping, f.sources)
                && !intentForecastRequired(AvoidanceForecastAlgorithm::destination, f.sources),
            "only stopping opts into shared explicit arrival coordination");
    const auto original = f.cache.actors[0].observation.preferred;
    AvoidanceIntentResult result;
    const auto command = f.propose(result);
    require(command && command->x > original.x && result.pairChecks == 2,
            "arriving body offers room to a participant outside, charging its pair checks");
    require(f.cache.actors[0].observation.preferred == original,
            "arrival proposal preserves observed host preference");
    f.cache.actors[0].braking = true;
    require(!f.propose(result), "explicit braking is never replaced by arrival yielding");
    f.cache.actors[0].braking = false;
    f.cache.actors[0].observation.state.velocity = {};
    require(!f.propose(result), "an already resting participant is not restarted");
}
void arrivalGuards() {
    ArrivalFixture f;
    AvoidanceIntentResult result;
    f.sources[1].controller = nullptr;
    require(!requiresStoppingArrival(f.sources) && !f.propose(result),
            "stationary occupation does not request cooperative movement");
    f.sources[1].controller = &f.other;
    f.settings.checks(1);
    result = {};
    require(!f.propose(result) && result.status == AvoidanceIntentStatus::budgetExhausted
                && result.pairChecks == 1,
            "arrival discovery respects remaining pair budget");
    f.settings.checks(100);
    Path loop;
    loop.points = {{{2.1F, 0, 0}}, {{10, 0, 0}}, {{10, 10, 0}}, {{3, 0, 0}}};
    require(f.controller.setMotionPlan(
                MotionPlan::buildConstrained(loop, f.base.support, f.base.profile.radius)),
            "returning arrival route");
    result = {};
    require(!f.propose(result), "region proximity cannot skip a returning route prefix");
    require(f.controller.setMotionPlan(requiredMotionPlan(f.base.controller), false),
            "intermediate span");
    require(!requiresStoppingArrival(f.sources) && !f.propose(result),
            "intermediate endpoints are not arrival regions");
}
void sharedArrivalClearance() {
    std::optional<Vec3> previous;
    for (const float slowdown : {.5F, 2.F, 8.F}) {
        ArrivalFixture f;
        auto settings = MovementControllerSettings{}.arrivalRadius(1);
        settings.slowdownDistance = slowdown;
        f.controller = MovementController(f.base.profile, settings);
        require(f.controller.setMotionPlan(requiredMotionPlan(f.base.controller)),
                "shared final-region plan");
        auto& state = f.cache.actors[0].observation.state;
        state.position = {2.99F, 0, 0};
        state.velocity = {.05F, 0, 0};
        require(f.controller.update(state, f.cache.timeStep).valid, "shared arrival progress");
        f.cache.actors[0].plan = requiredMotionPlan(f.controller).sharedPath();
        AvoidanceIntentResult result;
        const auto command = f.propose(result);
        require(command && (!previous || *command == *previous),
                "shared-goal clearance preserves its existing bounded preference");
        previous = command;
    }
}
void nearbyArrivalRecovery(Vec3 forward, float scale) {
    ArrivalFixture f;
    auto profile = f.base.profile;
    profile.radius *= scale;
    profile.height *= scale;
    profile.maximumSpeed *= scale;
    profile.maximumAcceleration *= scale;
    profile.maximumDeceleration *= scale;
    profile.maximumJerk *= scale;
    for (auto& actor : f.cache.actors) {
        actor.observation.profile = intentKinematicProfile(profile);
        actor.observation.radius = profile.radius;
        actor.observation.clearanceRadius = profile.radius;
        actor.observation.effectiveMaximumSpeed = profile.maximumSpeed;
    }
    const Vec3 origin = Vec3{7, -11, 5} * scale;
    const auto plan = [&](float goal) {
        Path path;
        path.points = {{origin}, {origin + forward * (goal * scale)}};
        return MotionPlan::buildConstrained(path, f.base.support, profile.radius);
    };
    const auto placeOther = [&](float goal, float radius) {
        f.other =
            MovementController(profile, MovementControllerSettings{}.arrivalRadius(radius * scale));
        require(f.other.setMotionPlan(plan(goal)), "distinct final-region plan");
        f.cache.actors[1].plan = requiredMotionPlan(f.other).sharedPath();
    };
    std::optional<float> previous;
    for (const float slowdown : {.5F, 2.F, 8.F}) {
        auto settings = MovementControllerSettings{}.arrivalRadius(.25F * scale);
        settings.slowdownDistance = slowdown * scale;
        settings.waypointTolerance *= scale;
        settings.lookAheadDistance *= scale;
        settings.progress.minimumProgressDistance *= scale;
        f.controller = MovementController(profile, settings);
        require(f.controller.setMotionPlan(plan(3)),
                "nearby recovery preserves the original supported route");
        f.cache.actors[0].plan = requiredMotionPlan(f.controller).sharedPath();
        auto& state = f.cache.actors[0].observation.state;
        state.position = origin + forward * (2.99F * scale);
        state.velocity = forward * (.05F * scale);
        state.acceleration = {};
        state.forward = forward;
        state.up = std::abs(forward.z) > 0 ? Vec3{0, 1, 0} : Vec3{0, 0, 1};
        f.cache.actors[1].observation.state.position = origin;
        require(f.controller.update(state, f.cache.timeStep).valid, "nearby arrival progress");
        placeOther(3.7F, .25F);
        require(!requiresStoppingArrival(f.sources),
                "distinct nearby goals preserve ordinary reactive admission before recovery");
        AvoidanceIntentResult result;
        const auto command = f.propose(result);
        require(command && dot(*command, forward) > 0 && result.pairChecks == 2,
                "recovery offers room for a distinct nearby final region");
        require(!previous || dot(*command, forward) < *previous,
                "the user's larger slowdown distance reduces near-centre yielding speed");
        previous = dot(*command, forward);
        f.cache.actors[1].observation.state.position = origin + forward * (3.5F * scale);
        result = {};
        require(!f.propose(result),
                "a neighbour inside its own distinct region is not waiting outside self's goal");
        f.cache.actors[1].observation.state.position = origin;
        placeOther(20.F, .25F);
        result = {};
        require(!f.propose(result), "disjoint arrival-clearance envelopes do not induce yielding");
        placeOther(3.7F, 0);
        result = {};
        require(!f.propose(result),
                "inherited waypoint precision does not enable regional yielding");
        placeOther(3.7F, .25F);
        state.position = origin + forward * (3 * scale);
        state.velocity = forward * (1.e-6F * scale);
        require(f.controller.update(state, f.cache.timeStep).valid, "exact-centre observation");
        result = {};
        const auto stopped = f.propose(result);
        require(stopped && *stopped == Vec3{},
                "a safe residual velocity at the centre can capture exact rest while yielding");
        auto facing = profile;
        facing.moveOnlyInFacingDirection = true;
        f.controller = MovementController(facing, settings);
        require(f.controller.setMotionPlan(plan(3))
                    && f.controller.update(state, f.cache.timeStep).valid,
                "facing-constrained controller keeps its native supported motion");
        f.cache.actors[0].plan = requiredMotionPlan(f.controller).sharedPath();
        result = {};
        require(!f.propose(result),
                "optional inward yielding cannot bypass a facing-constrained model");
    }
}
class ShortSegments final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        return distance(a, b) <= .0084F;
    }
};
void refusedArrivalProposalKeepsStop() {
    ArrivalFixture f;
    f.cache.commands.resize(2);
    auto& observation = f.cache.actors[0].observation;
    observation.support = std::make_shared<ShortSegments>();
    observation.stamp = observation.support->stamp();
    const auto result = forecastStoppingIntents(f.cache, f.sources, f.settings);
    require(result.status == AvoidanceIntentStatus::success
                && f.cache.commands[0].x < observation.state.velocity.x,
            "a terrain-refused optional inward step retains the certified braking baseline");
}
} // namespace
void physicalArrivalContracts() {
    arrivalProposal();
    arrivalGuards();
    sharedArrivalClearance();
    for (const Vec3 forward : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F})
            for (const float scale : {.25F, 1.F, 4.F})
                nearbyArrivalRecovery(forward * sign, scale);
    refusedArrivalProposalKeepsStop();
}
