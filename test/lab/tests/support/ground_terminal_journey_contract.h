#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <sstream>

#include "../../src/physics/context.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_terminal_execution.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
struct TerminalJourneyCase {
    float scale;
    bool turn;
    std::size_t restSteps, approachSteps;
    bool execute, complete;
};
inline void terminalJourneyCase(const TerminalJourneyCase& value) {
    withFixture(value.scale,
                value.turn,
                false,
                false,
                SmoothingMode::linear,
                [&](const Scenario& scenario,
                    const NavigationAgentSettings& settings,
                    NavigationEngine& engine,
                    NavigationEngineAgentHandle agent,
                    PhysicsWorld& world,
                    Vec3 offset) {
                    std::ostringstream trace;
                    AttemptJourney journey{
                        scenario,
                        settings,
                        engine,
                        agent,
                        world,
                        offset,
                        trace,
                        physics_detail::PhysicsBranchWork{2 * scenario.maximumSteps * 20000},
                        value.restSteps,
                        value.approachSteps,
                        value.execute};
                    const bool outward = journey.travel(scenario.agent.goal, 0);
                    const bool returning = outward && journey.travel(scenario.agent.start, 1);
                    require(returning == value.complete,
                            "full physical round trip respects its explicit terminal policy");
                    require(journey.elapsed <= 2 * scenario.maximumSteps,
                            "no physical deadline enlargement");
                    std::cout << "ground_terminal_journey_case execute=" << value.execute
                              << " complete=" << returning << " updates=" << journey.elapsed
                              << " work=" << journey.work.used() << '\n';
                });
}
struct TerminalObservationCase {
    bool moving;
    std::size_t remaining;
    bool arrived;
};
inline void terminalJourneyObservation(float scale,
                                       bool turn,
                                       float sign,
                                       const TerminalObservationCase& value) {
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
            if (value.moving) {
                setup.previous = world.state().velocity;
                const auto request =
                    turn ? Vec3{0, sign * .2F * scale, 0} : Vec3{sign * .2F * scale, 0, 0};
                require(world
                            .stepWithReceipt(
                                request, float(setup.ticks) * scenario.timeStep, scenario.timeStep)
                            .succeeded(),
                        "actual gentle motion before the remaining-horizon test");
                ++setup.ticks;
                require(world.state().velocity != Vec3{}, "horizon source is actually moving");
            }
            const auto before = world.state();
            const auto goal = before.position - offset
                              + (turn ? Vec3{0, sign * .19F * scale, .1F * scale}
                                      : Vec3{sign * .19F * scale, 0, .1F * scale});
            auto bounded = scenario;
            bounded.maximumSteps = value.remaining;
            std::ostringstream trace;
            AttemptJourney journey{bounded,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   physics_detail::PhysicsBranchWork{20000},
                                   64,
                                   8,
                                   true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            if (value.moving) {
                if (turn)
                    journey.control.steering = sign * .1F;
                else
                    journey.control.throttle = sign * .1F;
            }
            const bool arrived = journey.travel(goal, 0);
            require(arrived == value.arrived && journey.elapsed <= setup.ticks + value.remaining,
                    "terminal outcome respects the actual remaining physical slots");
            if (!value.arrived || !value.moving)
                require(journey.elapsed == setup.ticks && sameInputState(before, world.state()),
                        "refusal or observed rest performs no extra actual step");
            if (!value.arrived)
                require(journey.terminalFailure
                            && journey.terminalFailure->status
                                   == GroundTerminalStepStatus::horizonRejected,
                        "moving source keeps its typed horizon refusal");
            else if (!value.moving)
                require(!journey.terminalFailure && journey.work.used() == 0,
                        "already observed rest needs no physics attempt or command");
            else
                require(
                    !journey.terminalFailure && journey.elapsed > setup.ticks
                        && world.state().velocity == Vec3{} && journey.previousVelocity == Vec3{},
                    "bounded continuation actually reaches rest, with original acknowledgements");
        });
}
inline void groundTerminalJourneyContracts() {
    std::cout << "ground_terminal_journey_contract_begin\n";
    // Same owners/limits: retain the original failure, then the explicit composed
    // execution. The transformed case exercises the same shared pipeline.
    const std::array cases{TerminalJourneyCase{1, false, 0, 0, false, false},
                           TerminalJourneyCase{1, false, 64, 8, true, true},
                           TerminalJourneyCase{.5F, true, 64, 8, true, true}};
    for (const auto& value : cases)
        terminalJourneyCase(value);
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (float sign : {-1.F, 1.F})
                for (auto value : {TerminalObservationCase{false, 1, true},
                                   TerminalObservationCase{true, 1, false},
                                   TerminalObservationCase{true, 8, false},
                                   TerminalObservationCase{true, 52, true},
                                   TerminalObservationCase{true, 72, true}})
                    terminalJourneyObservation(scale, turn, sign, value);
    std::cout << "ground_terminal_journey_contract round_trips=2 legacy_refusals=1 "
                 "horizon_refusals=24 observed_rest=12 bounded_rest=12 full_rest=12\n";
}
} // namespace rgn::test_lab::test::ground
