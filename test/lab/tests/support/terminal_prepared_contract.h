#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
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
#include <type_traits>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_continuation.h"
#include "ground_goal_contract.h"
#include "ground_step_admission.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::terminal_prepared {
using namespace physics_detail;
using namespace ground;
enum class Mode {
    complete,
    abandoned,
    duplicate,
    staleSource,
    admission
};
struct AdmissionFailure {};
class RejectAdmission final : public IGroundStepAdmission {
public:
    explicit RejectAdmission(bool throws) : throws_(throws) {}
    [[nodiscard]] bool admit(const GroundStepAdmissionRequest&) const override {
        ++calls;
        if (throws_)
            throw AdmissionFailure{};
        return false;
    }
    mutable std::size_t calls{};

private:
    bool throws_;
};
using Sequence = PhysicsVelocitySequence;
using Candidate = GroundTerminalCandidate<Sequence>;
using Execution = GroundTerminalExecution<Sequence>;
using Prepared = Execution::PreparedStep<PhysicsWorldAttempt>;
static_assert(!std::is_copy_constructible_v<Prepared> && !std::is_move_constructible_v<Prepared>);

struct Context {
    const Scenario& scenario;
    MovementController& cursor;
    PhysicsWorld& world;
    Vec3 offset, endpoint;
    float tolerance;
    const IPhysicsWorkerAdmission& workers;
    const RetainedMemoryBudget& memory;
    PhysicsBranchWork& work;
    const Candidate& candidate;
    std::size_t setup;

    GroundContinuationPolicy policy() const {
        const auto& plan = *cursor.motionPlan();
        return {cursor.agent(),
                *plan.constraint(),
                plan.clearanceRadius(),
                offset,
                endpoint,
                tolerance};
    }
};

inline void checkPrepared(const Prepared& step,
                          const Context& f,
                          const PhysicsState& source,
                          float time,
                          std::size_t index) {
    require(step.prepared() && step.result().status == GroundTerminalStepStatus::prepared
                && !step.result().succeeded() && !step.result().application
                && step.result().certificate.accepted() && step.source() && step.command()
                && sameInputState(step.source()->observation, source)
                && step.source()->simulationTime == time
                && step.command()->velocity == f.candidate.sequence.at(index)
                && step.command()->interval == f.scenario.timeStep
                && sameInputState(source, f.world.state()),
            "prepared lease exposes exact closed source/command/full certificate without a World "
            "apply");
}
inline void stopped(Execution& execution,
                    PhysicsWorldAttempt& attempt,
                    Context& f,
                    const PhysicsState& source) {
    const auto used = f.work.used();
    const auto repeated =
        execution.step(attempt, f.world, f.policy(), {}, PhysicsApplicationPermission::permitted);
    require(execution.phase() == GroundTerminalPhase::refused && !repeated.application
                && !repeated.succeeded() && f.work.used() == used
                && sameInputState(source, f.world.state()),
            "terminal executor does not replay, renew permission or update World again");
}
inline void negative(Context& f, Mode mode, bool throws) {
    Execution execution{f.candidate, f.candidate.sequence.size()};
    const float time = float(f.setup) * f.scenario.timeStep;
    PhysicsWorldAttempt attempt{f.world, f.workers, f.memory, f.work, 16384, 0, time};
    const auto source = f.world.state();
    const auto before = f.work.used();
    {
        auto step = execution.prepare(attempt, f.policy(), Vec3{});
        checkPrepared(step, f, source, time, 0);
        require(f.work.used() > before && !attempt.applicationConsumed(),
                "preparation spends real work but neither applies nor refunds it");
        if (mode == Mode::abandoned) {
            // The lease's scope is the explicit abandonment; no apply call.
        } else if (mode == Mode::duplicate) {
            const auto used = f.work.used();
            auto other = execution.prepare(attempt, f.policy(), Vec3{});
            require(!step.prepared() && !other.prepared() && f.work.used() == used,
                    "second preparation terminates the pending owner before any new replay");
            const auto first = step.apply(f.world, PhysicsApplicationPermission::permitted);
            const auto second = other.apply(f.world, PhysicsApplicationPermission::permitted);
            require(!first.application && !second.application && !attempt.applicationConsumed(),
                    "neither invalidated lease may apply a command");
        } else if (mode == Mode::staleSource) {
            require(f.world.allowSleeping(true), "explicit host mutation after preparation");
            const auto result = step.apply(f.world, PhysicsApplicationPermission::permitted);
            const auto* cause = result.application
                                    ? std::get_if<PhysicsBranchFailure>(&*result.application)
                                    : nullptr;
            require(result.status == GroundTerminalStepStatus::applicationRejected && cause
                        && *cause == PhysicsBranchFailure::staleSource
                        && attempt.applicationConsumed() && !attempt.acknowledgedSource(),
                    "prepared certificate never bypasses the live stale-source refusal");
        } else {
            RejectAdmission gate{throws};
            bool caught{};
            std::optional<GroundTerminalStepResult> result;
            try {
                result = step.apply(f.world, PhysicsApplicationPermission::permitted, &gate);
            } catch (const AdmissionFailure&) {
                caught = true;
            }
            require(caught == throws && gate.calls == 1 && !attempt.applicationConsumed()
                        && (!result
                            || (result->status == GroundTerminalStepStatus::admissionRejected
                                && !result->application)),
                    "one original admission refusal or exception before physical application");
        }
    }
    require(!attempt.acknowledgedSource() && sameInputState(source, f.world.state()),
            "abandonment and rejection never invent physical effects or acknowledgement");
    stopped(execution, attempt, f, source);
}
inline std::size_t complete(Context& f) {
    Execution execution{f.candidate, f.candidate.sequence.size()};
    Vec3 previous = f.world.state().velocity;
    for (std::size_t i = 0; i < f.candidate.sequence.size(); ++i) {
        const auto source = f.world.state();
        const float time = float(f.setup + i) * f.scenario.timeStep;
        PhysicsWorldAttempt attempt{f.world, f.workers, f.memory, f.work, 16384, 0, time};
        auto step = execution.prepare(
            attempt, f.policy(), (source.velocity - previous) / f.scenario.timeStep);
        checkPrepared(step, f, source, time, i);
        const auto result = step.apply(f.world, PhysicsApplicationPermission::permitted);
        require(result.succeeded() && result.physics() && attempt.applicationConsumed()
                    && attempt.acknowledgedSource() && execution.consumed() == i + 1
                    && sameInputState(result.physics()->observation,
                                      result.certificate.first.value().observation),
                "one real update acknowledges exactly the prepared first response");
        previous = source.velocity;
        const auto used = f.work.used();
        const auto actual = f.world.state();
        const auto repeated = step.apply(f.world, PhysicsApplicationPermission::permitted);
        require(!repeated.application && !repeated.succeeded() && f.work.used() == used
                    && sameInputState(actual, f.world.state()),
                "consumed lease cannot replay a receipt or another physical command");
    }
    const auto final = f.world.state();
    const auto derivative = (final.velocity - previous) / f.scenario.timeStep;
    const auto observed = f.cursor.update({final.position - f.offset, final.velocity, derivative},
                                          f.scenario.timeStep);
    require(execution.phase() == GroundTerminalPhase::completed && observed.valid
                && observed.reachedPathEnd && final.velocity == Vec3{} && derivative == Vec3{},
            "split sequence actually completes the same ordered route at physical rest");
    return execution.consumed();
}
inline std::size_t exercise(float scale, bool turn, Mode mode, bool throws) {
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
            const auto source = world.state();
            const float sign = turn ? -1.F : 1.F;
            const auto goal =
                source.position - offset
                + (turn ? Vec3{0, sign * .196F * scale, 0} : Vec3{sign * .196F * scale, 0, 0});
            std::ostringstream trace;
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   PhysicsBranchWork{2 * scenario.maximumSteps * 20000}};
            auto cursor = journey.controller(goal);
            const auto& plan = *cursor.motionPlan();
            const auto endpoint = plan.path().points.back().position;
            const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            std::optional<Candidate> candidate;
            {
                PhysicsWorldAttempt attempt{world,
                                            workers,
                                            *memory,
                                            journey.work,
                                            16384,
                                            0,
                                            float(setup.ticks) * scenario.timeStep};
                candidate = prepareGroundTerminal(attempt.preview(),
                                                  {cursor.agent(),
                                                   *plan.constraint(),
                                                   plan.clearanceRadius(),
                                                   offset,
                                                   endpoint,
                                                   settings.tracking.arrivalTolerance,
                                                   {},
                                                   1},
                                                  Sequence{map, {}, {}, 8, 64, scenario.timeStep});
            }
            require(candidate && candidate->certificate.accepted(),
                    "existing certified terminal family selected");
            Context f{scenario,
                      cursor,
                      world,
                      offset,
                      endpoint,
                      settings.tracking.arrivalTolerance,
                      workers,
                      *memory,
                      journey.work,
                      *candidate,
                      setup.ticks};
            const auto frames =
                mode == Mode::complete ? complete(f) : (negative(f, mode, throws), std::size_t{});
            std::cout << "terminal_prepared_case scale=" << scale << " turn=" << turn
                      << " category=" << int(mode) << " throws=" << throws << " frames=" << frames
                      << " work=" << journey.work.used() << '\n';
            return frames;
        });
}
inline void run() {
    std::cout << "terminal_prepared_contract_begin\n";
    std::size_t frames{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            for (auto mode : {Mode::complete, Mode::abandoned, Mode::duplicate, Mode::staleSource})
                frames += exercise(scale, turn, mode, false);
            for (bool throws : {false, true})
                frames += exercise(scale, turn, Mode::admission, throws);
        }
    require(frames == std::size_t{6} * (8 + 64), "six complete actual terminal sequences");
    std::cout << "terminal_prepared_contract cases=36 categories=5 sequences=6 frames=" << frames
              << '\n';
}
} // namespace rgn::test_lab::test::terminal_prepared
