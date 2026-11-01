#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_tracking_continuation.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
enum class RecompositionMutation {
    permission,
    relocation,
    replacement,
    hostStep,
    latePermission
};
struct RecompositionCase {
    RecompositionMutation mutation;
    float scale;
    bool turn;
    bool reverse;
    SmoothingMode smoothing;
};

// Explicit TEST host operations, never a navigation fallback. In particular,
// replacing World initializes a different body; this is not an instantaneous
// stopping capability of the previous body. Host updates acknowledge their real
// receipt/time under the same work ledger before any new navigation Intent.
inline void mutateRecompositionSource(RecompositionMutation mutation,
                                      AttemptJourney& journey,
                                      const Terrain& terrain,
                                      PhysicsWorkerBudget& workers,
                                      const RetainedMemoryBudget& memory) {
    auto& world = journey.world;
    switch (mutation) {
        case RecompositionMutation::permission:
        case RecompositionMutation::latePermission:
            require(world.allowSleeping(true), "explicit host permission update");
            break;
        case RecompositionMutation::relocation: {
            PhysicsWorld moved{std::move(world)};
            world = std::move(moved);
            break;
        }
        case RecompositionMutation::replacement:
            require(world.initialize(terrain, journey.scenario, world.state().position),
                    "host explicitly replaces World at the observed position");
            // The new body has its own stationary initial observation. No
            // derivative history or retained control from the old body applies.
            journey.previousVelocity = world.state().velocity;
            journey.control = {};
            break;
        case RecompositionMutation::hostStep: {
            const auto before = world.state();
            const auto time = float(journey.elapsed) * journey.scenario.timeStep;
            physics_detail::PhysicsWorldAttempt host{
                world, workers, memory, journey.work, 16384, 0, time};
            const auto applied =
                host.apply(world,
                           {},
                           time,
                           journey.scenario.timeStep,
                           physics_detail::PhysicsApplicationPermission::permitted);
            const auto* receipt = std::get_if<PhysicsStepResult>(&applied);
            require(receipt && receipt->succeeded(), "one explicitly authorized host update");
            journey.previousVelocity = before.velocity;
            journey.control = {};
            ++journey.elapsed;
            break;
        }
    }
}

inline void recompositionJourneyCase(const RecompositionCase& value) {
    withFixture(
        value.scale,
        value.turn,
        value.reverse,
        false,
        value.smoothing,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = restingSource(world, scenario);
            const auto maximumWork = 2 * scenario.maximumSteps * 20000;
            std::ostringstream trace;
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   physics_detail::PhysicsBranchWork{maximumWork},
                                   64,
                                   8,
                                   true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            auto cursor = journey.controller(scenario.agent.goal);
            const auto resolved = cursor.motionPlan()->path().points.back().position;
            const auto required =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(required.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            AttemptJourney::TrackingContinuation old{GroundClampedStoppingFamily{}};
            {
                const auto source = world.state();
                const auto time = float(journey.elapsed) * scenario.timeStep;
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, journey.work, 16384, 0, time};
                motion_detail::ControllerStepTransaction publication{cursor};
                const auto first = old.step(journey,
                                            cursor,
                                            attempt,
                                            map,
                                            source,
                                            scenario.agent.goal,
                                            resolved,
                                            time,
                                            0,
                                            0,
                                            scenario.maximumSteps);
                require(first.status == GroundTrackingAdvance::continued
                            && attempt.applicationConsumed(),
                        "original Intent advances once with a real retained continuation");
                publication.commit();
            }
            const Terrain terrain{scenario};
            if (value.mutation != RecompositionMutation::latePermission)
                mutateRecompositionSource(value.mutation, journey, terrain, workers, *memory);
            {
                const auto time = float(journey.elapsed) * scenario.timeStep;
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, journey.work, 16384, 0, time};
                if (value.mutation == RecompositionMutation::latePermission)
                    mutateRecompositionSource(value.mutation, journey, terrain, workers, *memory);
                const auto source = world.state();
                const auto elapsed = journey.elapsed;
                require(!old.advance(journey, cursor, attempt, source, scenario.maximumSteps, 0, 1)
                            && sameInputState(source, world.state()) && journey.elapsed == elapsed,
                        "old continuation refuses before any new physical update");
                const auto used = journey.work.used();
                require(!old.advance(journey, cursor, attempt, source, scenario.maximumSteps, 0, 2)
                            && journey.work.used() == used,
                        "refusal never authorizes its own retry or refresh");
            }
            require(memory->used() == 0 && world.actuationObservation(),
                    "old attempt releases resources; host observes the current body");
            const auto credits = journey.work.used();
            const auto elapsed = journey.elapsed;
            // Explicit NEW host authorization, not a refusal callback.
            // travel creates a fresh route/cursor/continuation from that
            // observation, keeping this SAME ledger, time and body owner.
            require(journey.travel(scenario.agent.goal, 0),
                    "newly authorized composition reaches the goal at actual rest");
            require(journey.elapsed - setup.ticks <= scenario.maximumSteps,
                    "first leg including the interrupted prefix stays within its deadline");
            require(journey.travel(scenario.agent.start, 1),
                    "new composition returns through the same physical pipeline");
            require(journey.elapsed > elapsed && journey.work.used() > credits
                        && journey.elapsed - setup.ticks <= 2 * scenario.maximumSteps
                        && journey.work.used() <= maximumWork && world.state().velocity == Vec3{}
                        && journey.previousVelocity == Vec3{},
                    "actual ordered arrivals retain cumulative work and observed derivatives");
            std::cout << "ground_recomposition_result mutation=" << int(value.mutation)
                      << " scale=" << value.scale << " smoothing=" << int(value.smoothing)
                      << " updates=" << journey.elapsed << " work=" << journey.work.used()
                      << " before_work=" << credits << " before_updates=" << elapsed
                      << " completed=1\n";
        });
}

inline void groundRecompositionContracts() {
    const std::array cases{
        RecompositionCase{
            RecompositionMutation::permission, .5F, false, false, SmoothingMode::linear},
        RecompositionCase{
            RecompositionMutation::relocation, 1.F, true, true, SmoothingMode::cubicHermite},
        RecompositionCase{RecompositionMutation::replacement,
                          2.F,
                          false,
                          true,
                          SmoothingMode::gradientDescentNaturalSpline},
        RecompositionCase{RecompositionMutation::hostStep, 1.F, true, false, SmoothingMode::linear},
        RecompositionCase{RecompositionMutation::latePermission,
                          .5F,
                          true,
                          true,
                          SmoothingMode::gradientDescentNaturalSpline}};
    for (const auto& value : cases)
        recompositionJourneyCase(value);
    std::cout << "ground_recomposition_contract categories=5 round_trips=5 source_renewals=0\n";
}
} // namespace rgn::test_lab::test::ground
