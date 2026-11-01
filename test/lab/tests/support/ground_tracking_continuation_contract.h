#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"
#include "ground_tracking_continuation.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
using ContractContinuation = GroundTrackingContinuation<GroundClampedStoppingFamily>;
static_assert(!GroundStoppingFamily<int>);
static_assert(!GroundContinuationJourney<int>);
struct ConstantStoppingFamily {
    [[nodiscard]] PhysicsVelocitySequence
    operator()(PhysicsVelocitySequence value, Vec3, Vec3) const {
        return value;
    }
};
static_assert(GroundStoppingFamily<ConstantStoppingFamily>);

inline std::size_t drainWork(physics_detail::PhysicsBranchWork& work) {
    std::size_t count{};
    while (work.admit())
        ++count;
    return count;
}
struct WorkScopeFailure {};
inline void trackingWorkContracts() {
    for (std::size_t maximum : {0U, 1U, 8U, 64U})
        for (auto reserved : {std::size_t{0},
                              std::size_t{1},
                              maximum,
                              maximum + 1,
                              std::numeric_limits<std::size_t>::max()}) {
            physics_detail::PhysicsBranchWork work{maximum};
            auto& borrower = work;
            const auto available = maximum - std::min(maximum, reserved);
            const auto spent = work.withReserved(reserved, [&] {
                require(borrower.remaining() == available,
                        "same ledger borrower sees the scoped ceiling");
                return drainWork(borrower);
            });
            require(spent == available && work.used() == spent
                        && work.remaining() == maximum - spent,
                    "restoring the ceiling never restores already consumed work");
            require(drainWork(work) == maximum - spent && work.used() == maximum && !work.admit(),
                    "oversized/zero reservations neither overflow nor mint parent work");
        }
    physics_detail::PhysicsBranchWork nested{9};
    nested.withReserved(4, [&] {
        require(nested.admit(), "outer allowance has one operation");
        nested.withReserved(2, [&] {
            require(drainWork(nested) == 2, "inner scope reduces current remaining work");
        });
        require(drainWork(nested) == 2 && nested.used() == 5,
                "inner scope restores only the outer ceiling");
    });
    require(nested.remaining() == 4 && nested.used() == 5,
            "nested scopes preserve the unspent parent reserve");
    physics_detail::PhysicsBranchWork throwing{8};
    bool caught{};
    try {
        throwing.withReserved(3, [&] {
            require(throwing.admit(), "charged operation before throw");
            throw WorkScopeFailure{};
        });
    } catch (const WorkScopeFailure&) {
        caught = true;
    }
    require(caught && throwing.used() == 1 && throwing.remaining() == 7,
            "original exception and debit survive scope destruction");
    for (std::size_t count : {0U, 1U, 8U, 72U}) {
        std::size_t measured = count + 1;
        for (std::size_t remaining = 1; remaining <= count; ++remaining)
            measured += remaining + 6;
        require(ContractContinuation::stoppingCredits(count) == measured,
                "reserve covers all suffix replays, actual applies, captures and independent "
                "initial check");
    }
    caught = false;
    try {
        static_cast<void>(
            ContractContinuation::stoppingCredits(std::numeric_limits<std::size_t>::max()));
    } catch (const std::overflow_error&) {
        caught = true;
    }
    require(caught, "unrepresentable stopping work never wraps into a small allowance");
    std::cout << "tracking_work_contract variants=20 categories=5 nested=1 exception=1\n";
}

inline void trackingSequenceContracts() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            const Vec3 axis = turn ? Vec3{0, scale, 0} : Vec3{scale, 0, 0};
            const physics_detail::VelocityControlMap map{{{axis}}};
            const ClampedVelocitySequence tail{{map, {}, {}, 8, 64, 1.F / 64}, axis, {}};
            const auto reproduced = GroundClampedStoppingFamily{}(
                tail.value, tail.sourceVelocity, tail.sourceAcceleration);
            const auto substituted =
                ConstantStoppingFamily{}(tail.value, tail.sourceVelocity, tail.sourceAcceleration);
            const GroundTrackingSequence prefix{axis * .5F, tail};
            NavigationMotionControl control;
            control.throttle = .5F;
            const auto changed = prefix.withControl(control);
            require(prefix.valid() && changed.valid() && prefix.size() == 73
                        && prefix.interval() == tail.interval() && changed.at(0) == prefix.at(0),
                    "changing selectable tail never changes the fixed first request or grid");
            for (std::size_t i = 0; i < tail.size(); ++i)
                require(reproduced.at(i) == tail.at(i) && substituted.at(i) == tail.value.at(i)
                            && prefix.at(i + 1) == tail.at(i)
                            && changed.at(i + 1) == tail.withControl(control).at(i),
                        "every owned prefix/tail sample preserves ordering and endpoint commands");
            auto invalid = prefix;
            invalid.first.x = std::numeric_limits<float>::quiet_NaN();
            require(!invalid.valid() && prefix.valid(),
                    "invalid prefix is rejected without mutating the original value");
        }
    ContractContinuation owner{GroundClampedStoppingFamily{}};
    bool refused{};
    try {
        owner.acknowledge({}, std::nullopt);
    } catch (const std::runtime_error&) {
        refused = true;
    }
    require(refused, "acknowledgement without a prepared candidate cannot create a backup");
    std::cout << "tracking_sequence_contract variants=6 categories=5\n";
}
inline void retainedStoppingWorkCase(float scale, bool reverse) {
    withFixture(
        scale,
        false,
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
                64,
                8,
                true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            auto cursor = journey.controller(scenario.agent.goal);
            const auto goal = cursor.motionPlan()->path().points.back().position;
            const auto required =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(required.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            ContractContinuation continuation{GroundClampedStoppingFamily{}};
            {
                const auto source = world.state();
                const float time = float(journey.elapsed) * scenario.timeStep;
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, journey.work, 16384, 0, time};
                motion_detail::ControllerStepTransaction publication{cursor};
                const auto first = continuation.step(journey,
                                                     cursor,
                                                     attempt,
                                                     map,
                                                     source,
                                                     scenario.agent.goal,
                                                     goal,
                                                     time,
                                                     0,
                                                     0,
                                                     scenario.maximumSteps);
                require(first.status == GroundTrackingAdvance::continued
                            && attempt.applicationConsumed(),
                        "one real acknowledged tracking step retains its certified stopping tail");
                require(world.state().velocity != Vec3{},
                        "retained quota recovery starts from actual motion, not an already parked "
                        "body");
                publication.commit();
            }
            const auto steps = journey.terminalApproachSteps + journey.neutralPreviewSteps;
            const auto reserve = ContractContinuation::stoppingCredits(steps);
            const auto before = journey.work.used(), available = journey.work.remaining();
            require(available >= reserve, "fixture has the derived complete stopping allowance");
            journey.work.withReserved(available - reserve, [&] {
                for (std::size_t i = 0; i < steps; ++i) {
                    const auto source = world.state();
                    const float time = float(journey.elapsed) * scenario.timeStep;
                    physics_detail::PhysicsWorldAttempt attempt{
                        world, workers, *memory, journey.work, 16384, 0, time};
                    motion_detail::ControllerStepTransaction publication{cursor};
                    const auto stopped = continuation.step(journey,
                                                           cursor,
                                                           attempt,
                                                           map,
                                                           source,
                                                           scenario.agent.goal,
                                                           goal,
                                                           time,
                                                           0,
                                                           i + 1,
                                                           scenario.maximumSteps - i - 1);
                    require(stopped.status == GroundTrackingAdvance::continued
                                && attempt.applicationConsumed(),
                            "quota-refused new preparation explicitly continues the already "
                            "retained physical stop");
                    publication.commit();
                }
                require(journey.work.remaining() == 0 && journey.work.used() - before == reserve,
                        "derived reserve is sufficient and exactly charged through actual source "
                        "validation/application");
            });
            require(journey.work.used() - before == reserve
                        && journey.work.remaining() == available - reserve
                        && world.state().velocity == Vec3{} && journey.previousVelocity == Vec3{}
                        && distance(world.state().position - offset, goal)
                               > settings.tracking.arrivalTolerance,
                    "restoring outer allowance refunds no work and does not upgrade physical rest "
                    "to arrival");
        });
}

enum class ContinuationMutation {
    sleepPermission,
    moveBack,
    replacement,
    externalStep,
    latePermission
};
inline void continuationSourceCase(float scale, bool active, ContinuationMutation mutation) {
    withFixture(
        scale,
        active,
        !active,
        false,
        SmoothingMode::linear,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = restingSource(world, scenario);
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
                64,
                8,
                true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            auto cursor = journey.controller(scenario.agent.goal);
            const auto goal = cursor.motionPlan()->path().points.back().position;
            const auto required =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(required.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            ContractContinuation continuation{GroundClampedStoppingFamily{}};
            {
                const auto source = world.state();
                const float time = float(journey.elapsed) * scenario.timeStep;
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, journey.work, 16384, 0, time};
                motion_detail::ControllerStepTransaction publication{cursor};
                const auto first = continuation.step(journey,
                                                     cursor,
                                                     attempt,
                                                     map,
                                                     source,
                                                     scenario.agent.goal,
                                                     goal,
                                                     time,
                                                     0,
                                                     0,
                                                     scenario.maximumSteps);
                require(first.status == GroundTrackingAdvance::continued
                            && attempt.applicationConsumed(),
                        "real first receipt retains a source-bound stopping proposal");
                publication.commit();
            }
            auto invalid = scenario;
            invalid.agent.radius = -1;
            const Terrain terrain{scenario};
            const auto unchanged = world.state();
            require(!world.initialize(terrain, invalid, unchanged.position)
                        && sameInputState(world.state(), unchanged) && world.actuationObservation(),
                    "refused initialization and read-only observation preserve the live source");
            if (active) {
                const float time = float(journey.elapsed) * scenario.timeStep;
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, journey.work, 16384, 0, time};
                require(continuation.advance(
                            journey, cursor, attempt, world.state(), scenario.maximumSteps, 0, 1),
                        "unchanged source continues after read-only queries and refused "
                        "initialization");
            }
            const auto mutate = [&] {
                switch (mutation) {
                    case ContinuationMutation::sleepPermission:
                    case ContinuationMutation::latePermission:
                        require(world.allowSleeping(true),
                                "explicit serialized sleep permission update");
                        break;
                    case ContinuationMutation::moveBack: {
                        PhysicsWorld moved{std::move(world)};
                        world = std::move(moved);
                        break;
                    }
                    case ContinuationMutation::replacement:
                        require(world.initialize(terrain, scenario, world.state().position),
                                "explicit replacement authority at the same position");
                        break;
                    case ContinuationMutation::externalStep:
                        require(world
                                    .stepWithReceipt({},
                                                     float(journey.elapsed) * scenario.timeStep,
                                                     scenario.timeStep)
                                    .succeeded(),
                                "explicit host step outside this retained sequence");
                        break;
                }
            };
            if (mutation != ContinuationMutation::latePermission)
                mutate();
            const float time = float(journey.elapsed) * scenario.timeStep;
            physics_detail::PhysicsWorldAttempt attempt{
                world, workers, *memory, journey.work, 16384, 0, time};
            if (mutation == ContinuationMutation::latePermission)
                mutate();
            const auto before = world.state();
            const auto elapsed = journey.elapsed;
            const bool accepted =
                continuation.advance(journey, cursor, attempt, before, scenario.maximumSteps, 0, 2);
            require(!accepted && sameInputState(world.state(), before)
                        && journey.elapsed == elapsed,
                    "authorized host mutation never renews the old continuation or advances the "
                    "replacement body");
            const auto used = journey.work.used();
            require(
                !continuation.advance(journey, cursor, attempt, before, scenario.maximumSteps, 0, 3)
                    && journey.work.used() == used && sameInputState(world.state(), before),
                "invalidated continuation remains terminal without implicit recapture or retry");
            std::optional<GroundTerminalExecution<AttemptJourney::TerminalSequence>> execution;
            const auto arrival = journey.prepareArrival(
                cursor, attempt, map, continuation, execution, before, goal, 0, 3);
            require(arrival == GroundArrivalStage::refused && journey.terminalFailure
                        && journey.terminalFailure->certificate.replay.failure
                               == physics_detail::PhysicsBranchFailure::staleSource
                        && !execution && journey.work.used() == used
                        && sameInputState(world.state(), before),
                    "arrival consumer preserves source refusal without reporting exhausted work");
        });
}

inline void continuationSourceContracts() {
    for (float scale : {.5F, 1.F, 2.F})
        for (bool active : {false, true})
            for (auto mutation : {ContinuationMutation::sleepPermission,
                                  ContinuationMutation::moveBack,
                                  ContinuationMutation::replacement,
                                  ContinuationMutation::externalStep,
                                  ContinuationMutation::latePermission})
                continuationSourceCase(scale, active, mutation);
    std::cout << "continuation_source_contract variants=30 categories=5\n";
}

inline void arrivalSourceCase(float scale, bool reverse) {
    withFixture(
        scale,
        false,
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
            std::ostringstream trace;
            AttemptJourney journey{scenario,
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
            auto cursor = journey.controller(source.position - offset + Vec3{.1F * scale, 0, 0});
            const auto& plan = *cursor.motionPlan();
            const auto goal = plan.path().points.back().position;
            const auto required =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(required.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            auto& work = journey.work;
            std::optional<GroundTerminalExecution<PhysicsVelocitySequence>> execution;
            const auto policy = [&] {
                return GroundContinuationPolicy{cursor.agent(),
                                                *plan.constraint(),
                                                plan.clearanceRadius(),
                                                offset,
                                                goal,
                                                settings.tracking.arrivalTolerance};
            };
            {
                physics_detail::PhysicsWorldAttempt attempt{world,
                                                            workers,
                                                            *memory,
                                                            work,
                                                            16384,
                                                            0,
                                                            float(setup.ticks) * scenario.timeStep};
                ContractContinuation withheld{GroundClampedStoppingFamily{}};
                std::optional<GroundTerminalExecution<AttemptJourney::TerminalSequence>> none;
                const auto used = work.used();
                const auto refused = work.withReserved(work.remaining(), [&] {
                    return journey.prepareArrival(
                        cursor, attempt, {}, withheld, none, source, goal, 0, 0);
                });
                require(refused == GroundArrivalStage::refused && journey.terminalFailure
                            && journey.terminalFailure->certificate.replay.failure
                                   == physics_detail::PhysicsBranchFailure::workLimit
                            && !none && !attempt.applicationConsumed() && work.used() == used
                            && sameInputState(world.state(), source),
                        "unavailable arrival work retains its own cause without source renewal");
                const PhysicsVelocitySequence prototype{{}, {}, {}, 8, 64, scenario.timeStep};
                const auto prepared = prepareGroundTerminal(attempt.preview(),
                                                            {cursor.agent(),
                                                             *plan.constraint(),
                                                             plan.clearanceRadius(),
                                                             offset,
                                                             goal,
                                                             settings.tracking.arrivalTolerance,
                                                             {},
                                                             1},
                                                            prototype);
                require(prepared.certificate.accepted(),
                        "real neutral arrival sequence is fully certified");
                execution.emplace(prepared, prepared.sequence.size());
                const auto first =
                    execution->step(attempt,
                                    world,
                                    policy(),
                                    {},
                                    physics_detail::PhysicsApplicationPermission::permitted);
                require(first.succeeded() && first.physics() && first.physics()->succeeded()
                            && execution->consumed() == 1,
                        "one actual arrival update establishes its acknowledged source identity");
            }
            require(world.allowSleeping(true),
                    "authorized no-op permission update after first arrival command");
            const auto before = world.state();
            physics_detail::PhysicsWorldAttempt attempt{world,
                                                        workers,
                                                        *memory,
                                                        work,
                                                        16384,
                                                        0,
                                                        float(setup.ticks + 1) * scenario.timeStep};
            const auto used = work.used();
            const auto rejected =
                execution->step(attempt,
                                world,
                                policy(),
                                {},
                                physics_detail::PhysicsApplicationPermission::permitted);
            require(
                rejected.status == GroundTerminalStepStatus::certificateRejected
                    && rejected.certificate.replay.failure
                           == physics_detail::PhysicsBranchFailure::staleSource
                    && !rejected.application && work.used() == used
                    && !attempt.applicationConsumed() && execution->consumed() == 1
                    && sameInputState(world.state(), before),
                "arrival executor rejects changed lineage before replay or physical publication");
            const auto again =
                execution->step(attempt,
                                world,
                                policy(),
                                {},
                                physics_detail::PhysicsApplicationPermission::permitted);
            require(!again.application && work.used() == used
                        && sameInputState(world.state(), before),
                    "arrival lineage rejection is terminal without a fresh grant");
        });
}

inline void trackingContinuationContracts() {
    continuationSourceContracts();
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            arrivalSourceCase(scale, reverse);
    std::cout << "arrival_source_contract variants=6 stale_publications=0\n";
    trackingWorkContracts();
    trackingSequenceContracts();
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            retainedStoppingWorkCase(scale, reverse);
    std::cout << "tracking_reserved_stop variants=6 categories=5 actual_stopping_steps=432\n";
}
} // namespace rgn::test_lab::test::ground
