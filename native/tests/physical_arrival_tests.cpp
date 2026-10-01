#include "physical_arrival_tests.h"

#include <beyond_the_stars/motion/avoidance/intents/intent_forecast_strategy.h>
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_cache.h>
#include <beyond_the_stars/motion/avoidance/intents/stopping_arrival.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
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
        require(controller.setMotionPlan(*base.controller.motionPlan())
                    && other.setMotionPlan(*base.controller.motionPlan()),
                "arrival plans");
        cache.actors.reserve(2);
        for (std::size_t i = 0; i < 2; ++i) {
            auto& actor = cache.actors.emplace_back(&cache.resource);
            actor.id = i + 1;
            actor.plan = controller.motionPlan()->sharedPath();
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
    require(f.controller.setMotionPlan(*f.base.controller.motionPlan(), false),
            "intermediate span");
    require(!requiresStoppingArrival(f.sources) && !f.propose(result),
            "intermediate endpoints are not arrival regions");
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
    refusedArrivalProposalKeepsStop();
}
