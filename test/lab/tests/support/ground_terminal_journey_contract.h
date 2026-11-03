#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <streambuf>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_journey_observation.h"
#include "ground_recomposition_contract.h"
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
enum class IntentSelectionCase {
    body,
    deferred,
    exception,
    invalid,
    invalidRequest
};
class IntentSelectionFailure final : public std::runtime_error {
public:
    IntentSelectionFailure() : std::runtime_error("fixture intent selection failed") {}
};
class IntentSelectionProbe final : public motion_detail::IDrivenIntentSelection {
public:
    explicit IntentSelectionProbe(IntentSelectionCase mode) : mode_(mode) {}
    mutable std::size_t calls{};
    motion_detail::DrivenIntentSelection select(const MovementCommand& intent) const override {
        ++calls;
        require(intent.valid, "selector only receives valid native intent");
        if (mode_ == IntentSelectionCase::exception)
            throw IntentSelectionFailure{};
        if (mode_ == IntentSelectionCase::invalid)
            return motion_detail::DrivenIntentSelection::unsupported;
        return mode_ == IntentSelectionCase::body
                   ? motion_detail::DrivenIntentSelection::prepareBody
                   : motion_detail::DrivenIntentSelection::deferBody;
    }

private:
    IntentSelectionCase mode_;
};
inline auto controlFields(const NavigationMotionControl& value) {
    return std::array{value.throttle,
                      value.brake,
                      value.steering,
                      value.pitch,
                      value.yaw,
                      value.roll,
                      value.lift};
}
inline void intentSelectionCase(float scale, IntentSelectionCase mode) {
    withFixture(
        scale,
        false,
        false,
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
            auto cursor = journey.controller(scenario.agent.goal);
            const MovementState state{source.position - offset,
                                      source.velocity,
                                      (source.velocity - setup.previous) / scenario.timeStep};
            const auto preview = [&] {
                motion_detail::ControllerStepTransaction checkpoint{cursor};
                return motion_detail::ControllerIntentAccess::follow(
                    cursor, state, scenario.timeStep, false);
            };
            const auto before = preview();
            const auto resources =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(resources.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            physics_detail::PhysicsWorldAttempt attempt{world,
                                                        workers,
                                                        *memory,
                                                        journey.work,
                                                        16384,
                                                        0,
                                                        float(setup.ticks) * scenario.timeStep};
            const physics_detail::PhysicsMotionDriverRollout rollout{
                attempt.preview(), map, offset};
            NavigationDrivenState observed;
            observed.motion.state = rollout.sourceState();
            observed.observedAcceleration = state.acceleration;
            if (mode == IntentSelectionCase::invalidRequest)
                observed.motion.state.linearVelocity.x = std::numeric_limits<float>::quiet_NaN();
            const auto credits = journey.work.used();
            IntentSelectionProbe selection{mode};
            std::optional<NavigationDrivenStepOrigin> origin{
                NavigationDrivenStepOrigin::hostParking};
            motion_detail::DrivenStepPreparation result;
            bool threw{};
            try {
                motion_detail::ControllerStepTransaction admission{cursor};
                result = motion_detail::prepareDrivenStep(cursor,
                                                          rollout,
                                                          journey.dynamics(),
                                                          observed,
                                                          scenario.timeStep,
                                                          false,
                                                          &origin,
                                                          &selection);
            } catch (const IntentSelectionFailure&) {
                threw = true;
            }
            require(threw == (mode == IntentSelectionCase::exception),
                    "original selector exception propagates without a body fallback");
            require(selection.calls == (mode == IntentSelectionCase::invalidRequest ? 0U : 1U),
                    "one selection after request validation, never a retry");
            if (mode == IntentSelectionCase::body) {
                motion_detail::ControllerStepTransaction admission{cursor};
                std::optional<NavigationDrivenStepOrigin> original;
                const auto legacy = motion_detail::driveMovementStep(cursor,
                                                                     rollout,
                                                                     journey.dynamics(),
                                                                     observed,
                                                                     scenario.timeStep,
                                                                     false,
                                                                     &original);
                require(!result.deferredIntent && origin == original
                            && result.movement.status == legacy.status
                            && result.movement.modelSteps == legacy.modelSteps
                            && result.movement.movement.valid == legacy.movement.valid
                            && result.movement.movement.desiredVelocity
                                   == legacy.movement.desiredVelocity
                            && controlFields(result.movement.next.control)
                                   == controlFields(legacy.next.control),
                        "explicit body selection preserves the original driven path");
            } else {
                require(!origin && journey.work.used() == credits
                            && result.movement.modelSteps == 0,
                        "deferral, refusal and throw spend no ordinary model credits");
                require(bool(result.deferredIntent) == (mode == IntentSelectionCase::deferred),
                        "only a valid alternative selection emits its geometric intent");
            }
            const auto after = preview();
            require(sameInputState(source, world.state()) && before.target == after.target
                        && before.remainingDistance == after.remainingDistance
                        && before.pathPointIndex == after.pathPointIndex
                        && before.desiredVelocity == after.desiredVelocity,
                    "selection never applies a body and provisional tracking is restored");
        });
}
inline void groundIntentSelectionContracts() {
    for (float scale : {.5F, 1.F, 2.F})
        for (auto mode : {IntentSelectionCase::body,
                          IntentSelectionCase::deferred,
                          IntentSelectionCase::exception,
                          IntentSelectionCase::invalid,
                          IntentSelectionCase::invalidRequest})
            intentSelectionCase(scale, mode);
    std::cout << "ground_intent_selection_contract cases=15 categories=5\n";
}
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
            require(trace.str().empty(),
                    "ordered terminal strategy is selected before an ordinary driven fit");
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
    groundRecompositionContracts();
    groundIntentSelectionContracts();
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
enum class JourneyObservationCase {
    accepted,
    writerFailure,
    workFailure,
    storageFailure,
    invalidClock
};
class ObservationWriterFailure final : public std::runtime_error {
public:
    ObservationWriterFailure() : std::runtime_error("fixture observation writer failed") {}
};
class ObservationFailureBuffer final : public std::streambuf {
protected:
    int_type overflow(int_type) override {
        throw ObservationWriterFailure{};
    }
};
inline void checkJourneyObservation(const GroundJourneyObservation& observation,
                                    JourneyObservationCase mode,
                                    physics_detail::PhysicsBranchWork& work) {
    ObservationFailureBuffer buffer;
    std::ostream rejected{&buffer};
    rejected.exceptions(std::ios::badbit);
    std::ostringstream output;
    try {
        const auto facts =
            observation.report(mode == JourneyObservationCase::writerFailure ? rejected : output);
        require(mode == JourneyObservationCase::accepted && facts.modelSteps == 28
                    && facts.permitted <= facts.feasible && facts.feasible <= facts.modelSteps,
                "finite observation reports its original evaluated samples");
    } catch (const ObservationWriterFailure&) {
        require(mode == JourneyObservationCase::writerFailure && work.used() == 0,
                "original writer exception before physical capture");
        std::ostream silent{&buffer};
        bool rejectedState{};
        try {
            static_cast<void>(observation.report(silent));
        } catch (const std::ios_base::failure&) {
            rejectedState = true;
        }
        require(rejectedState && work.used() == 0,
                "failed stream state also refuses before capture");
    } catch (const physics_detail::PhysicsRolloutError& error) {
        require((mode == JourneyObservationCase::workFailure
                 && error.cause == physics_detail::PhysicsBranchFailure::workLimit)
                    || (mode == JourneyObservationCase::invalidClock
                        && error.cause == physics_detail::PhysicsBranchFailure::invalidClock),
                "original work/clock cause is preserved without retry");
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        require(mode == JourneyObservationCase::storageFailure && work.used() == 1,
                "storage release never refunds the admitted capture operation");
    }
}
inline void journeyObservationCase(float scale, JourneyObservationCase mode) {
    withFixture(
        scale,
        false,
        false,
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
                                   physics_detail::PhysicsBranchWork{
                                       mode == JourneyObservationCase::workFailure ? 0UL : 20000UL},
                                   64,
                                   8,
                                   true};
            auto cursor = journey.controller(scenario.agent.goal);
            const auto preview = [&] {
                motion_detail::ControllerStepTransaction checkpoint{cursor};
                return motion_detail::ControllerIntentAccess::follow(
                    cursor,
                    {source.position - offset,
                     source.velocity,
                     (source.velocity - setup.previous) / scenario.timeStep},
                    scenario.timeStep,
                    false);
            };
            const auto before = preview();
            const auto resources =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(
                mode == JourneyObservationCase::storageFailure ? 0 : resources.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            constexpr float grid[]{-1.F, 0.F, 1.F};
            const auto time = mode == JourneyObservationCase::invalidClock
                                  ? std::numeric_limits<float>::quiet_NaN()
                                  : float(setup.ticks) * scenario.timeStep;
            const GroundJourneyObservation observation{{cursor,
                                                        world,
                                                        workers,
                                                        *memory,
                                                        journey.work,
                                                        map,
                                                        journey.dynamics(),
                                                        offset,
                                                        setup.previous,
                                                        {},
                                                        scenario.timeStep,
                                                        time,
                                                        0,
                                                        16384,
                                                        grid}};
            checkJourneyObservation(observation, mode, journey.work);
            const auto after = preview();
            require(sameInputState(source, world.state()) && memory->used() == 0
                        && before.valid == after.valid && before.target == after.target
                        && before.remainingDistance == after.remainingDistance
                        && before.pathPointIndex == after.pathPointIndex
                        && before.desiredVelocity == after.desiredVelocity,
                    "observation restores tracking and releases memory without actual movement");
        });
}
inline void groundJourneyObservationContracts() {
    std::cout << "ground_journey_observation_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (auto mode : {JourneyObservationCase::accepted,
                          JourneyObservationCase::writerFailure,
                          JourneyObservationCase::workFailure,
                          JourneyObservationCase::storageFailure,
                          JourneyObservationCase::invalidClock})
            journeyObservationCase(scale, mode);
    std::cout << "ground_journey_observation_contract cases=15 categories=5\n";
}
} // namespace rgn::test_lab::test::ground
