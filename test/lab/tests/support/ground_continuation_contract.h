#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>

#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_continuation.h"
#include "ground_goal_contract.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
inline void continuationCase(float scale, bool turn, bool reverse) {
    withFixture(
        scale,
        turn,
        reverse,
        false,
        SmoothingMode::linear,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = restingSource(world, scenario);
            const auto source = world.state();
            const auto goal = source.position - offset
                              + (turn ? Vec3{0, .1F * scale, 0} : Vec3{.1F * scale, 0, 0});
            std::ostringstream trace;
            PhysicsBranchWork work{20000};
            AttemptJourney journey{
                scenario, settings, engine, agent, world, offset, trace, PhysicsBranchWork{20000}};
            const auto cursor = journey.controller(goal);
            const auto& plan = *cursor.motionPlan();
            const auto endpoint = plan.path().points.back().position;
            const auto extent = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(extent.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const float time = float(setup.ticks) * scenario.timeStep;
            PhysicsWorldAttempt attempt{world, workers, *memory, work, 16384, 0, time};
            const auto neutral = [](std::size_t) { return Vec3{}; };
            GroundContinuationPolicy policy{cursor.agent(),
                                            *plan.constraint(),
                                            plan.clearanceRadius(),
                                            offset,
                                            endpoint,
                                            settings.tracking.arrivalTolerance};
            const auto before = work.used();
            const auto accepted = certifyPhysicsContinuation(
                attempt.preview(), source, {}, 64, scenario.timeStep, neutral, policy);
            require(accepted.accepted() && accepted.first && accepted.last
                        && accepted.replay.written == 64 && policy.steps.supported == 64
                        && accepted.finalAcceleration == Vec3{} && work.used() - before == 65
                        && !accepted.refusedStep,
                    "whole real neutral continuation certifies rest without refund");

            GroundContinuationPolicy outside{cursor.agent(),
                                             *plan.constraint(),
                                             plan.clearanceRadius(),
                                             offset,
                                             endpoint + Vec3{2 * scale, 0, 0},
                                             settings.tracking.arrivalTolerance};
            const auto rejected = certifyPhysicsContinuation(
                attempt.preview(), source, {}, 64, scenario.timeStep, neutral, outside);
            require(!rejected.accepted() && rejected.replay.succeeded
                        && rejected.failure == PhysicsContinuationFailure::terminal
                        && !rejected.refusedStep,
                    "complete supported replay does not imply arrival in another goal");

            GroundContinuationPolicy unsupported{cursor.agent(),
                                                 *plan.constraint(),
                                                 plan.clearanceRadius(),
                                                 offset + Vec3{0, 0, 2 * scale},
                                                 endpoint,
                                                 settings.tracking.arrivalTolerance};
            const auto spatial = certifyPhysicsContinuation(
                attempt.preview(), source, {}, 64, scenario.timeStep, neutral, unsupported);
            require(!spatial.accepted() && spatial.replay.succeeded
                        && spatial.failure == PhysicsContinuationFailure::support
                        && unsupported.steps.supported == 0,
                    "an incompatible body-anchor frame cannot certify swept support");
            require(spatial.refusedStep && spatial.refusedStep->index == 0
                        && sameInputState(spatial.refusedStep->before, source)
                        && spatial.refusedStep->acceleration == Vec3{}
                        && sameInputState(spatial.refusedStep->receipt.observation,
                                          spatial.first->observation),
                    "first unsupported real step survives the remaining 63 observations");

            // Invalid input must not restart the backend, consume work or call policy.
            const auto invalidBefore = work.used();
            const auto invalid = certifyPhysicsContinuation(
                attempt.preview(), source, {}, 0, scenario.timeStep, neutral, policy);
            require(!invalid.accepted() && !invalid.first
                        && invalid.failure == PhysicsContinuationFailure::invalidInput
                        && !invalid.refusedStep && work.used() == invalidBefore,
                    "empty sequence has no physical stopping certificate");
            require(attempt.validateSource(world, time) == PhysicsBranchFailure::none
                        && sameInputState(world.state(), source) && !attempt.applicationConsumed(),
                    "all certificates are closed forecasts, never live applications");
            GroundStoppingPolicy stopping{
                {cursor.agent(), *plan.constraint(), plan.clearanceRadius(), offset},
                GroundRestRule{}};
            const auto stopBefore = work.used();
            const auto stopped = certifyPhysicsContinuation(
                attempt.preview(), source, {}, 64, scenario.timeStep, neutral, stopping);
            require(stopped.accepted() && stopped.first && stopped.last
                        && stopped.replay.written == 64 && stopping.steps.supported == 64
                        && stopped.finalAcceleration == Vec3{} && work.used() - stopBefore == 65
                        && sameInputState(stopped.first->observation, accepted.first->observation)
                        && sameInputState(stopped.last->observation, accepted.last->observation)
                        && !stopped.refusedStep && !attempt.applicationConsumed()
                        && sameInputState(world.state(), source),
                    "rest-only and arrival adapters share actual step checks and charged replay; "
                    "a stop certificate has no destination or application authority");
        });
}

struct WrongTerminalRule {
    bool operator()(const PhysicsState&, Vec3, Vec3) const;
};
static_assert(!GroundTerminalRule<WrongTerminalRule>);

inline void terminalPropertyContracts() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (float sign : {-1.F, 1.F}) {
                const Vec3 axis = turn ? Vec3{0, sign, 0} : Vec3{sign, 0, 0};
                const Vec3 goal = Vec3{3, -2, .5F} * scale;
                const Vec3 offset{0, 0, .75F * scale};
                const float tolerance = .5F * scale;
                const GroundRestRule stop;
                const GroundArrivalRule arrival{goal, tolerance};
                PhysicsState state;
                state.position = goal + offset;
                require(stop(state, {}, offset) == PhysicsContinuationFailure::none
                            && arrival(state, {}, offset) == PhysicsContinuationFailure::none,
                        "observed rest inside the selected goal satisfies both terminal scopes");
                state.position += axis * (2 * tolerance);
                require(stop(state, {}, offset) == PhysicsContinuationFailure::none
                            && arrival(state, {}, offset) == PhysicsContinuationFailure::terminal,
                        "physical rest away from the goal is never upgraded to arrival");
                state.position = goal + offset;
                state.velocity = axis * scale;
                require(stop(state, {}, offset) == PhysicsContinuationFailure::terminal
                            && arrival(state, {}, offset) == PhysicsContinuationFailure::terminal,
                        "neither terminal scope can park a moving observation");
                state.velocity = {};
                require(stop(state, axis * scale, offset) == PhysicsContinuationFailure::terminal
                            && arrival(state, axis * scale, offset)
                                   == PhysicsContinuationFailure::terminal,
                        "a single zero velocity cannot erase the preceding acceleration");
                state.position += axis * tolerance;
                require(stop(state, {}, offset) == PhysicsContinuationFailure::none
                            && arrival(state, {}, offset) == PhysicsContinuationFailure::none,
                        "inclusive owning radius and center/anchor frame remain unchanged");
            }
    std::cout << "ground_terminal_properties variants=12 categories=5 producers=2 goal_bytes="
              << sizeof(GroundContinuationPolicy) << " stop_bytes=" << sizeof(GroundStoppingPolicy)
              << '\n';
}

// Scripted branch only for protocol faults difficult to trigger in a real solver.
// Physical successes/support/endpoint checks above always use the actual World.
struct ContinuationFaultBranch {
    PhysicsBranchWork& work;
    PhysicsState source;
    std::size_t ticks{};
    bool failPhysics{};
    PhysicsBranchFailure restart() {
        ticks = 0;
        return work.admit() ? PhysicsBranchFailure::none : PhysicsBranchFailure::workLimit;
    }
    PhysicsBranchStep step(Vec3, float interval) {
        if (!work.admit())
            return {PhysicsBranchFailure::workLimit, std::nullopt, float(ticks) * interval};
        ++ticks;
        const PhysicsStepResult receipt{PhysicsStepPhase::completed,
                                        failPhysics && ticks == 2
                                            ? PhysicsStepFailure::backendUpdate
                                            : PhysicsStepFailure::none,
                                        source,
                                        double(interval),
                                        0};
        return {PhysicsBranchFailure::none, receipt, float(ticks) * interval};
    }
};
struct ContinuationFaultPolicy {
    std::size_t steps{}, terminals{};
    PhysicsContinuationFailure middle;
    PhysicsContinuationFailure step(const PhysicsState&, Vec3, const PhysicsState&, float) {
        ++steps;
        if (steps == 2)
            return middle;
        if (steps == 3 && middle != PhysicsContinuationFailure::none)
            return middle == PhysicsContinuationFailure::dynamics
                       ? PhysicsContinuationFailure::support
                       : PhysicsContinuationFailure::dynamics;
        return PhysicsContinuationFailure::none;
    }
    PhysicsContinuationFailure terminal(const PhysicsState&, Vec3) {
        ++terminals;
        return PhysicsContinuationFailure::none;
    }
};
inline void continuationFaults() {
    const auto neutral = [](std::size_t) { return Vec3{}; };
    for (auto cause : {PhysicsContinuationFailure::dynamics, PhysicsContinuationFailure::support}) {
        PhysicsContinuationCertificate retained;
        const PhysicsState source{{1, 2, 3}, {4, 5, 6}};
        {
            PhysicsBranchWork work{20};
            ContinuationFaultBranch branch{work, source};
            ContinuationFaultPolicy policy{0, 0, cause};
            retained =
                certifyPhysicsContinuation(branch, source, {7, 8, 9}, 4, .1F, neutral, policy);
            require(!retained.accepted() && retained.failure == cause
                        && retained.replay.written == 4 && policy.steps == 4
                        && policy.terminals == 0 && retained.first && retained.last
                        && work.used() == 5,
                    "later different refusal and successful suffix never erase the first cause");
        }
        require(retained.refusedStep && retained.refusedStep->index == 1
                    && sameInputState(retained.refusedStep->before, source)
                    && retained.refusedStep->acceleration == Vec3{}
                    && sameInputState(retained.refusedStep->receipt.observation, source)
                    && retained.refusedStep->receipt.elapsedSeconds == double(.1F),
                "owned first-refusal facts outlive their branch and use preceding acceleration");
    }
    for (bool failedUpdate : {false, true}) {
        PhysicsBranchWork work{failedUpdate ? 20U : 3U};
        ContinuationFaultBranch branch{work, {}, 0, failedUpdate};
        ContinuationFaultPolicy policy{0, 0, PhysicsContinuationFailure::none};
        const auto result = certifyPhysicsContinuation(branch, {}, {}, 4, .1F, neutral, policy);
        require(!result.accepted() && result.failure == PhysicsContinuationFailure::replay
                    && result.replay.written == 2 && result.first && result.last
                    && policy.terminals == 0,
                "partial replay preserves receipts without a terminal promise");
        require(failedUpdate ? result.last->failure == PhysicsStepFailure::backendUpdate
                             : result.replay.failure == PhysicsBranchFailure::workLimit,
                "physics error and work refusal preserve distinct causes");
        require(
            failedUpdate
                ? result.refusedStep && result.refusedStep->index == 1
                      && result.refusedStep->receipt.failure == PhysicsStepFailure::backendUpdate
                : !result.refusedStep,
            "a failed receipt has a witness; exhausted work before a receipt does not invent one");
    }
}
inline void groundContinuationContracts() {
    std::cout << "ground_continuation_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (bool reverse : {false, true})
                continuationCase(scale, turn, reverse);
    continuationFaults();
    terminalPropertyContracts();
    std::cout << "ground_continuation_contract real_variants=12 physical_checks=60 protocol=4\n";
    std::cout << "ground_continuation_witness real=12 protocol=4 copies=2 certificate_bytes="
              << sizeof(PhysicsContinuationCertificate) << '\n';
}
} // namespace rgn::test_lab::test::ground
