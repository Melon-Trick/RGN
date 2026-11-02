#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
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
#include <stdexcept>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/driven_prediction.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_goal_contract.h"
#include "ground_step_admission.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_terminal_execution.h"
#include "ground_tracking_continuation.h"
#include "ground_tracking_contract.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::tracking_prepared_stop {
using namespace physics_detail;
using namespace ground;
using Continuation = GroundTrackingContinuation<GroundClampedStoppingFamily>;
enum class Mode {
    complete,
    abandon,
    stale,
    gate,
    binding
};

// Actual captured producer with no World, Engine, application or arrival stub.
// All behavioral values are bound explicitly from the existing fixture owner.
struct PreparationSource {
    const Scenario& scenario;
    PhysicsBranchWork& work;
    Vec3& previousVelocity;
    NavigationMotionControl& control;
    Vec3 offset;
    std::size_t terminalApproachSteps, neutralPreviewSteps;
    NavigationDrivenSettings settings;
    NavigationDrivenSettings dynamics() const {
        return settings;
    }
    motion_detail::DrivenStepPreparation prepareTracking(MovementController& cursor,
                                                         PhysicsWorldAttempt& attempt,
                                                         const VelocityControlMap& map,
                                                         const PhysicsState& source,
                                                         Vec3,
                                                         std::size_t,
                                                         std::size_t) const {
        const PhysicsMotionDriverRollout rollout{attempt.preview(), map, offset};
        NavigationDrivenState observed;
        observed.motion.state = rollout.sourceState();
        observed.observedAcceleration = (source.velocity - previousVelocity) / scenario.timeStep;
        observed.control = control;
        PhysicsDrivenMovementPreparation producer{attempt.preview(), rollout, map, offset};
        std::optional<NavigationDrivenStepOrigin> origin;
        const auto result = producer.prepare(cursor, settings, observed, scenario.timeStep, origin);
        require(result.movement.valid && origin == NavigationDrivenStepOrigin::model,
                "tracking-only source produces a real captured response without a live World");
        return {result, std::nullopt};
    }
};
struct ApplicationHost {
    PhysicsWorld& world;
    PhysicsBranchWork& work;
    Vec3& previousVelocity;
    NavigationMotionControl& control;
    std::size_t& elapsed;
    Vec3 offset;
    const IGroundStepAdmission* stepAdmission;
};
static_assert(GroundTrackingPreparationSource<PreparationSource>);
static_assert(!GroundArrivalPreparationSource<PreparationSource>);
static_assert(!GroundContinuationApplication<PreparationSource>);
static_assert(GroundContinuationApplication<ApplicationHost>);
static_assert(!GroundTrackingPreparationSource<ApplicationHost>);
static_assert(!GroundContinuationJourney<PreparationSource>
              && !GroundContinuationJourney<ApplicationHost>);

struct GateFailure {};
class RejectGate final : public IGroundStepAdmission {
public:
    explicit RejectGate(bool throws) : throws_(throws) {}
    bool admit(const GroundStepAdmissionRequest&) const override {
        ++calls;
        if (throws_)
            throw GateFailure{};
        return false;
    }
    mutable std::size_t calls{};

private:
    bool throws_;
};

struct Context {
    AttemptJourney& journey;
    MovementController& cursor;
    PreparationSource& source;
    ApplicationHost& host;
    const IPhysicsWorkerAdmission& workers;
    const RetainedMemoryBudget& memory;
    const VelocityControlMap& map;
    Vec3 goal;
};
inline void seed(Context& f, Continuation& continuation) {
    const auto source = f.host.world.state();
    const float time = float(f.host.elapsed) * f.journey.scenario.timeStep;
    PhysicsWorldAttempt attempt{f.host.world, f.workers, f.memory, f.host.work, 16384, 0, time};
    motion_detail::ControllerStepTransaction transaction{f.cursor};
    const auto selected = continuation.prepare(f.source,
                                               f.cursor,
                                               attempt,
                                               f.map,
                                               source,
                                               f.journey.scenario.agent.goal,
                                               0,
                                               0,
                                               f.journey.scenario.maximumSteps);
    require(selected.choice == GroundTrackingChoice::tracking && selected.continuation
                && selected.continuation->accepted()
                && sameInputState(source, f.host.world.state()),
            "pure preparation retains a certified tail before any host effect");
    const auto result =
        f.journey.applyTracking(attempt, f.map, selected.step.movement, source, time, f.goal);
    require(result == GroundTrackingApplication::continued
                && f.host.world.state().velocity != Vec3{},
            "one acknowledged tracking frame establishes a real moving source");
    continuation.acknowledge(f.host.world.state(), attempt.acknowledgedSource());
    transaction.commit();
}
inline GroundTrackingStopPreparation prepare(Context& f,
                                             Continuation& continuation,
                                             PhysicsWorldAttempt& attempt,
                                             Continuation::StopSlot& slot) {
    const auto source = f.host.world.state();
    const auto used = f.host.work.used();
    const auto count = f.source.terminalApproachSteps + f.source.neutralPreviewSteps;
    const auto result = continuation.prepareAdvance(f.cursor,
                                                    attempt,
                                                    source,
                                                    (source.velocity - f.host.previousVelocity)
                                                        / f.journey.scenario.timeStep,
                                                    f.host.offset,
                                                    count,
                                                    slot);
    require(result.prepared() && slot && slot->prepared() && !result.step.application
                && result.step.certificate.accepted() && !attempt.applicationConsumed()
                && sameInputState(source, f.host.world.state()),
            "stop preparation exposes the whole certified response without host effects");
    // Each retained replay has one restart; the first transition additionally
    // retains the independent initial whole-stop check, exactly as before.
    const auto restarts = result.replayedSteps / slot->result().certificate.replay.written;
    require((restarts == 1 || restarts == 2)
                && f.host.work.used() - used == result.replayedSteps + restarts,
            "all original stop replay receipts and restart operations remain paid");
    return result;
}
inline void terminal(Context& f,
                     Continuation& continuation,
                     PhysicsWorldAttempt& attempt,
                     Continuation::StopSlot& slot) {
    const auto used = f.host.work.used();
    const auto source = f.host.world.state();
    continuation.rejectAdvance(slot, attempt);
    const auto repeated = continuation.prepareAdvance(
        f.cursor, attempt, source, {}, f.host.offset, f.journey.scenario.maximumSteps, slot);
    require(
        !slot && !repeated.prepared()
            && repeated.step.status == GroundTerminalStepStatus::unavailable
            && f.host.work.used() == used && sameInputState(source, f.host.world.state()),
        "explicit rejection terminates the continuation without renewal, replay, refund or stop");
}
inline void binding(Context& f,
                    Continuation& continuation,
                    PhysicsWorldAttempt& attempt,
                    Continuation::StopSlot& slot,
                    bool wrongAttempt) {
    const auto source = f.host.world.state();
    bool rejected{};
    if (wrongAttempt) {
        PhysicsWorldAttempt other{f.host.world,
                                  f.workers,
                                  f.memory,
                                  f.host.work,
                                  16384,
                                  0,
                                  float(f.host.elapsed) * f.journey.scenario.timeStep};
        const auto used = f.host.work.used();
        try {
            static_cast<void>(continuation.applyAdvance(f.host, other, slot, 0, 0));
        } catch (const std::logic_error&) {
            rejected = true;
        }
        require(
            !other.applicationConsumed() && f.host.work.used() == used,
            "matching observations from another attempt cannot borrow the slot's actual receipt");
    } else {
        Continuation other{GroundClampedStoppingFamily{}};
        const auto used = f.host.work.used();
        try {
            static_cast<void>(other.applyAdvance(f.host, attempt, slot, 0, 0));
        } catch (const std::logic_error&) {
            rejected = true;
        }
        require(f.host.work.used() == used,
                "foreign continuation cannot consume the original grant");
    }
    require(rejected && slot->prepared() && !attempt.applicationConsumed()
                && sameInputState(source, f.host.world.state()),
            "binding mismatch touches neither owner nor World");
}
inline bool applyCase(Context& f,
                      Continuation& continuation,
                      PhysicsWorldAttempt& attempt,
                      Continuation::StopSlot& slot,
                      const GroundTrackingStopPreparation& prepared,
                      Mode mode,
                      bool variation,
                      std::size_t i) {
    const auto source = f.host.world.state();
    if (mode == Mode::abandon) {
        terminal(f, continuation, attempt, slot);
        return false;
    }
    if (mode == Mode::binding)
        binding(f, continuation, attempt, slot, variation);
    RejectGate gate{variation};
    if (mode == Mode::gate)
        f.host.stepAdmission = &gate;
    if (mode == Mode::stale)
        require(f.host.world.allowSleeping(true), "explicit host mutation after stop preparation");
    std::optional<GroundTerminalStepResult> result;
    bool threw{};
    try {
        result = continuation.applyAdvance(f.host, attempt, slot, 0, i);
    } catch (const GateFailure&) {
        threw = true;
    }
    f.host.stepAdmission = nullptr;
    if (mode == Mode::gate) {
        require(gate.calls == 1 && threw == variation && !attempt.applicationConsumed()
                    && sameInputState(source, f.host.world.state()),
                "single admission refusal/throw cannot apply or freeze a moving body");
        terminal(f, continuation, attempt, slot);
        return false;
    }
    if (mode == Mode::stale) {
        const auto* cause = result && result->application
                                ? std::get_if<PhysicsBranchFailure>(&*result->application)
                                : nullptr;
        require(cause && *cause == PhysicsBranchFailure::staleSource && !result->succeeded()
                    && !slot && !attempt.acknowledgedSource()
                    && sameInputState(source, f.host.world.state()),
                "live-source failure preserves its typed receipt and observed momentum");
        terminal(f, continuation, attempt, slot);
        return false;
    }
    require(result && result->succeeded() && result->physics() && !slot
                && sameInputState(result->physics()->observation,
                                  prepared.step.certificate.first->observation),
            "host application exactly acknowledges the prepared first response before "
            "releasing the slot");
    if (mode == Mode::binding) {
        terminal(f, continuation, attempt, slot);
        return true;
    }
    return true;
}

inline std::size_t exerciseStop(Context& f, Continuation& continuation, Mode mode, bool variation) {
    const auto count = f.source.terminalApproachSteps + f.source.neutralPreviewSteps;
    const auto frames = mode == Mode::complete ? count : 1U;
    std::size_t applied{};
    for (std::size_t i = 0; i < frames; ++i) {
        const float time = float(f.host.elapsed) * f.journey.scenario.timeStep;
        PhysicsWorldAttempt attempt{f.host.world, f.workers, f.memory, f.host.work, 16384, 0, time};
        Continuation::StopSlot slot;
        const auto prepared = prepare(f, continuation, attempt, slot);
        applied +=
            applyCase(f, continuation, attempt, slot, prepared, mode, variation, i) ? 1U : 0U;
    }
    if (mode != Mode::complete)
        return applied;
    require(f.host.world.state().velocity == Vec3{} && f.host.previousVelocity == Vec3{}
                && distance(f.host.world.state().position - f.host.offset, f.goal)
                       > f.journey.settings.tracking.arrivalTolerance,
            "whole stop reaches actual rest without inventing arrival");
    return applied;
}
inline std::size_t runCase(float scale, bool turn, Mode mode, bool variation) {
    return withFixture(
        scale,
        turn,
        turn,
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
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   PhysicsBranchWork{2 * scenario.maximumSteps * 20000},
                                   64,
                                   8,
                                   true};
            journey.elapsed = setup.ticks;
            journey.previousVelocity = setup.previous;
            auto cursor = journey.controller(scenario.agent.goal);
            const auto goal = cursor.motionPlan()->path().points.back().position;
            const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
            // Two distinct live attempts only for the binding negative witness;
            // this explicit fixture capacity does not change a runtime default.
            const std::size_t capacity = mode == Mode::binding && variation ? 2U : 1U;
            auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes * capacity);
            PhysicsWorkerBudget workers{memory, capacity, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            PreparationSource source{scenario,
                                     journey.work,
                                     journey.previousVelocity,
                                     journey.control,
                                     offset,
                                     journey.terminalApproachSteps,
                                     journey.neutralPreviewSteps,
                                     journey.dynamics()};
            ApplicationHost host{world,
                                 journey.work,
                                 journey.previousVelocity,
                                 journey.control,
                                 journey.elapsed,
                                 offset,
                                 nullptr};
            Context f{journey, cursor, source, host, workers, *memory, map, goal};
            Continuation continuation{GroundClampedStoppingFamily{}};
            seed(f, continuation);
            const auto stopped = exerciseStop(f, continuation, mode, variation);
            std::cout << "tracking_prepared_stop_case scale=" << scale << " turn=" << turn
                      << " category=" << int(mode) << " variation=" << variation
                      << " tracking=1 stopped=" << stopped << " work=" << journey.work.used()
                      << '\n';
            return stopped;
        });
}
inline void run() {
    std::cout << "tracking_prepared_stop_contract_begin\n";
    std::size_t stopped{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            for (auto mode : {Mode::complete, Mode::abandon, Mode::stale})
                stopped += runCase(scale, turn, mode, false);
            for (auto mode : {Mode::gate, Mode::binding})
                for (bool variation : {false, true})
                    stopped += runCase(scale, turn, mode, variation);
        }
    require(stopped == std::size_t{6} * (8 + 64) + 12,
            "six whole stops and twelve original-owner applications after binding refusal");
    std::cout
        << "tracking_prepared_stop_contract cases=42 categories=5 complete=6 tracking=42 stopped="
        << stopped << '\n';
}
} // namespace rgn::test_lab::test::tracking_prepared_stop
