#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include "../../src/physics/context.h"
#include "ground_world_fixture.h"

namespace rgn::test_lab::test::ground {

struct GoalSetup {
    std::size_t ticks{};
    Vec3 previous{};
};
inline GoalSetup restingSource(PhysicsWorld& world, const Scenario& scenario) {
    GoalSetup setup;
    for (; setup.ticks < scenario.maximumSteps; ++setup.ticks) {
        setup.previous = world.state().velocity;
        require(world.stepWithReceipt({}, float(setup.ticks) * scenario.timeStep, scenario.timeStep)
                    .succeeded(),
                "real neutral setup update");
        const auto actual = world.state();
        if (!actual.active && actual.velocity == Vec3{} && setup.previous == Vec3{}) {
            ++setup.ticks;
            return setup;
        }
    }
    throw std::runtime_error("physical goal contract setup did not settle");
}

enum class GoalCase {
    resolvedRest,
    movingBody,
    outsideResolved
};

// The same one-step consumer contract can replay the original private journey.
// Real World setup/observations only: no pose/velocity injection or parking promise.
template <class Journey>
void goalCase(float scale, bool turn, float sign, GoalCase mode) {
    withFixture(
        scale,
        turn,
        false,
        false,
        SmoothingMode::linear,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            auto setup = restingSource(world, scenario);
            if (mode == GoalCase::movingBody) {
                setup.previous = world.state().velocity;
                const auto request = turn ? Vec3{0, sign * scale, 0} : Vec3{sign * scale, 0, 0};
                require(world
                            .stepWithReceipt(
                                request, float(setup.ticks) * scenario.timeStep, scenario.timeStep)
                            .succeeded(),
                        "real moving source");
                ++setup.ticks;
                require(world.state().velocity != Vec3{}, "moving goal source is actually moving");
            }
            const auto start = world.state().position - offset;
            const auto horizontal = (mode == GoalCase::outsideResolved ? .199F : .19F) * scale;
            const auto vertical = (mode == GoalCase::outsideResolved ? 0.F : .1F) * scale;
            const auto goal = start
                              + (turn ? Vec3{0, sign * horizontal, vertical}
                                      : Vec3{sign * horizontal, 0, vertical});
            if (mode == GoalCase::resolvedRest)
                require(distance(start, goal) > settings.tracking.arrivalTolerance,
                        "requested goal alone cannot certify this arrival");
            auto bounded = scenario;
            bounded.maximumSteps = 1; // Explicit one-step contract, not a new navigation default.
            std::ostringstream trace;
            Journey journey{bounded,
                            settings,
                            engine,
                            agent,
                            world,
                            offset,
                            trace,
                            physics_detail::PhysicsBranchWork{20000}};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            const bool arrived = journey.travel(goal, 0);
            require(
                arrived == (mode == GoalCase::resolvedRest),
                "arrival uses resolved goal and observed rest, never raw goal or end flag alone");
            if (arrived) {
                const auto plan = engine.motionPlan(agent);
                require(plan && !plan->path().points.empty(),
                        "resolved endpoint remains inspectable");
                require(
                    distance(world.state().position - offset, plan->path().points.back().position)
                            <= settings.tracking.arrivalTolerance
                        && world.state().velocity == Vec3{},
                    "actual acknowledged pose lies inside the admitted endpoint radius");
            }
        });
}
template <class Journey>
void resolvedGoalContracts() {
    std::cout << "ground_goal_contract_begin\n";
    std::size_t cases{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (float sign : {-1.F, 1.F})
                for (auto mode :
                     {GoalCase::resolvedRest, GoalCase::movingBody, GoalCase::outsideResolved}) {
                    goalCase<Journey>(scale, turn, sign, mode);
                    ++cases;
                }
    require(cases == 36, "three real physical goal categories executed");
    std::cout << "ground_goal_contract_end cases=" << cases << '\n';
}
} // namespace rgn::test_lab::test::ground
