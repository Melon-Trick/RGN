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
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <variant>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_continuation.h"
#include "ground_goal_contract.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_preparation_contract.h"
#include "ground_terminal_sequence.h"
#include "ground_terminal_sequence_fixture.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
enum class TerminalCase {
    apply,
    denied,
    stale,
    quota,
    outside,
    failedReceipt,
    postUpdateThrow,
    mismatchedReceipt
};

// Revalidate a freshly captured source and the ENTIRE remaining continuation
// before each one-shot application. This test executor deliberately retains no
// speculative World rollback or permission after the actual receipt. With H
// controls it uses O(H^2) preview steps and O(1) retained values (backend costs
// excluded); no performance improvement or production execution mode claimed.
template <physics_detail::PhysicsCommandSequence Sequence>
inline bool refuseTerminalPublication(TerminalCase mode,
                                      PhysicsWorldAttempt& attempt,
                                      PhysicsWorld& world,
                                      const GroundTerminalCandidate<Sequence>& candidate,
                                      GroundContinuationPolicy policy,
                                      PhysicsBranchWork& work) {
    if (mode != TerminalCase::denied && mode != TerminalCase::stale)
        return false;
    if (mode == TerminalCase::stale)
        require(world.allowSleeping(false), "explicit host source mutation");
    const auto before = world.state();
    GroundTerminalExecution execution{candidate, candidate.sequence.size()};
    const auto result =
        execution.step(attempt,
                       world,
                       policy,
                       {},
                       mode == TerminalCase::denied ? PhysicsApplicationPermission::denied
                                                    : PhysicsApplicationPermission::permitted);
    require(result.status == GroundTerminalStepStatus::applicationRejected && result.application,
            "shared executor preserves the original application refusal");
    const auto& applied = *result.application;
    if (mode == TerminalCase::denied)
        require(std::get<PhysicsApplicationRefusal>(applied)
                    == PhysicsApplicationRefusal::permissionDenied,
                "certificate never creates application permission");
    else
        require(std::get<PhysicsBranchFailure>(applied) == PhysicsBranchFailure::staleSource,
                "certificate never renews its stale source");
    require(sameInputState(world.state(), before) && attempt.applicationConsumed(),
            "denied or stale publication consumes the attempt without a real step");
    const auto used = work.used();
    const auto repeated =
        execution.step(attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
    require(!repeated.succeeded() && !repeated.application && work.used() == used
                && execution.phase() == GroundTerminalPhase::refused,
            "a failed sequence never implicitly retries or renews permission");
    return true;
}

class TerminalPostUpdateFault final : public std::exception {};
// Fault delivery only AFTER the real World consumed its one actual update.
// Forward the original closed replay; never replace prediction or physics.
struct TerminalFaultAttempt {
    PhysicsWorldAttempt& attempt;
    TerminalCase mode;
    auto& preview() {
        return attempt.preview();
    }
    [[nodiscard]] bool continuesSource(const PhysicsSourceStamp& stamp) const noexcept {
        return attempt.continuesSource(stamp);
    }
    [[nodiscard]] auto acknowledgedSource() const noexcept {
        return attempt.acknowledgedSource();
    }
    PhysicsWorldApplication apply(PhysicsWorld& world,
                                  Vec3 request,
                                  float time,
                                  float interval,
                                  PhysicsApplicationPermission permission) {
        auto result = attempt.apply(world, request, time, interval, permission);
        auto* receipt = std::get_if<PhysicsStepResult>(&result);
        require(receipt && receipt->succeeded(),
                "one real World update before test acknowledgement fault");
        if (mode == TerminalCase::postUpdateThrow)
            throw TerminalPostUpdateFault{};
        if (mode == TerminalCase::failedReceipt)
            receipt->failure = PhysicsStepFailure::backendUpdate;
        else
            receipt->observation.position.x += 1; // Deliberately corrupt the receipt, not the body.
        return result;
    }
};
template <physics_detail::PhysicsCommandSequence Sequence>
inline bool terminalAcknowledgementFault(TerminalCase mode,
                                         PhysicsWorldAttempt& attempt,
                                         PhysicsWorld& world,
                                         const GroundTerminalCandidate<Sequence>& candidate,
                                         GroundContinuationPolicy policy,
                                         PhysicsBranchWork& work) {
    if (mode != TerminalCase::failedReceipt && mode != TerminalCase::postUpdateThrow
        && mode != TerminalCase::mismatchedReceipt)
        return false;
    const auto before = world.state();
    GroundTerminalExecution execution{candidate, candidate.sequence.size()};
    TerminalFaultAttempt fault{attempt, mode};
    bool threw{};
    std::optional<GroundTerminalStepResult> result;
    try {
        result = execution.step(fault, world, policy, {}, PhysicsApplicationPermission::permitted);
    } catch (const TerminalPostUpdateFault&) {
        threw = true;
    }
    require(threw == (mode == TerminalCase::postUpdateThrow)
                && !sameInputState(before, world.state()) && attempt.applicationConsumed()
                && execution.phase() == GroundTerminalPhase::refused,
            "post-effect failure never claims a World rollback or reusable sequence");
    if (result) {
        const auto& actualReceipt = std::get<PhysicsStepResult>(result->application.value());
        require(actualReceipt.completed() && execution.consumed() == 1,
                "completed failing acknowledgement still consumes one factual frame");
        if (mode == TerminalCase::failedReceipt)
            require(result->status == GroundTerminalStepStatus::applicationRejected
                        && actualReceipt.failure == PhysicsStepFailure::backendUpdate,
                    "original completed error receipt remains available");
        else
            require(result->status == GroundTerminalStepStatus::responseMismatch,
                    "corrupt receipt is an explicit response mismatch");
    }
    const auto used = work.used();
    const auto actual = world.state();
    const auto repeated =
        execution.step(attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
    require(!repeated.application && work.used() == used && sameInputState(actual, world.state()),
            "post-effect failure cannot trigger a second actual update");
    std::cout << "ground_terminal_ack_fault mode=" << int(mode) << " real_updates=1 threw=" << threw
              << '\n';
    return true;
}

// Independent resource probe, not a retry of the successful execution below.
// Its own exhausted test grant cannot finance a frame or renew this sequence.
template <physics_detail::PhysicsCommandSequence Sequence>
inline void terminalExecutionWorkLimit(PhysicsWorld& world,
                                       const GroundTerminalCandidate<Sequence>& candidate,
                                       GroundContinuationPolicy policy,
                                       const IPhysicsWorkerAdmission& workers,
                                       const RetainedMemoryBudget& memory,
                                       float time) {
    const auto before = world.state();
    PhysicsBranchWork limited{3};
    PhysicsWorldAttempt attempt{world, workers, memory, limited, 16384, 0, time};
    GroundTerminalExecution execution{candidate, candidate.sequence.size()};
    const auto result =
        execution.step(attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
    require(result.status == GroundTerminalStepStatus::certificateRejected
                && result.certificate.replay.failure == PhysicsBranchFailure::workLimit
                && !result.application && !attempt.applicationConsumed()
                && sameInputState(before, world.state()) && limited.used() == 3,
            "reforecast exhaustion preserves its cause without an application grant");
    const auto repeated =
        execution.step(attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
    require(!repeated.application && limited.used() == 3
                && execution.phase() == GroundTerminalPhase::refused,
            "work refusal terminates this execution without a fresh trial");
    std::cout << "ground_terminal_execution_quota used=3 real_updates=0\n";
}

inline void terminalCase(float scale, bool turn, bool reverse, TerminalCase mode) {
    std::cout << "ground_terminal_case scale=" << scale << " turn=" << turn
              << " reverse=" << reverse << " mode=" << int(mode) << '\n';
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
            const float sign = reverse ? -1.F : 1.F;
            const float displacement = (mode == TerminalCase::outside ? 2.F : .196F) * scale;
            const auto goal =
                source.position - offset
                + (turn ? Vec3{0, sign * displacement, 0} : Vec3{sign * displacement, 0, 0});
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
            const auto requirements = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(requirements.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            PhysicsBranchWork work{mode == TerminalCase::quota ? 3U
                                                               : 2 * scenario.maximumSteps * 20000};
            const float time = float(setup.ticks) * scenario.timeStep;
            const float speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            std::optional<GroundTerminalCandidate<PhysicsVelocitySequence>> candidate;
            {
                PhysicsWorldAttempt attempt{world, workers, *memory, work, 16384, 0, time};
                const GroundTerminalInput input{cursor.agent(),
                                                *plan.constraint(),
                                                plan.clearanceRadius(),
                                                offset,
                                                endpoint,
                                                settings.tracking.arrivalTolerance,
                                                {},
                                                1};
                try {
                    candidate = prepareGroundTerminal(
                        attempt.preview(),
                        input,
                        PhysicsVelocitySequence{map, {}, {}, 8, 64, scenario.timeStep});
                } catch (const PhysicsRolloutError& error) {
                    require(mode == TerminalCase::quota
                                && error.cause == PhysicsBranchFailure::workLimit && !error.receipt
                                && sameInputState(world.state(), source),
                            "quota terminates selection without a candidate or real step");
                    return;
                }
                require(mode != TerminalCase::quota && sameInputState(world.state(), source),
                        "terminal preparation never mutates the real source");
                std::cout << "ground_terminal_prepared accepted="
                          << candidate->certificate.accepted()
                          << " failure=" << int(candidate->certificate.failure)
                          << " evaluations=" << candidate->evaluations << " work=" << work.used()
                          << '\n';
                GroundContinuationPolicy policy{cursor.agent(),
                                                *plan.constraint(),
                                                plan.clearanceRadius(),
                                                offset,
                                                endpoint,
                                                settings.tracking.arrivalTolerance};
                if (mode == TerminalCase::outside) {
                    const auto used = work.used();
                    GroundTerminalExecution rejected{*candidate, scenario.maximumSteps};
                    const auto result = rejected.step(
                        attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
                    require(!candidate->certificate.accepted()
                                && result.status == GroundTerminalStepStatus::certificateRejected
                                && result.certificate.failure == candidate->certificate.failure
                                && result.certificate.replay.written
                                       == candidate->certificate.replay.written
                                && work.used() == used && !result.application,
                            "unprepared terminal handoff preserves its refusal without replay");
                    return;
                }
                require(candidate->certificate.accepted(),
                        "selected whole stopping sequence is admissible");
                GroundTerminalExecution truncated{*candidate, candidate->sequence.size() - 1};
                const auto used = work.used();
                const auto horizon = truncated.step(
                    attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
                require(horizon.status == GroundTerminalStepStatus::horizonRejected
                            && work.used() == used && !horizon.application
                            && !attempt.applicationConsumed(),
                        "remaining physical horizon refuses before replay or application");
                if (refuseTerminalPublication(mode, attempt, world, *candidate, policy, work)
                    || terminalAcknowledgementFault(mode, attempt, world, *candidate, policy, work))
                    return;
            }
            require(mode == TerminalCase::apply && candidate.has_value(),
                    "one permitted terminal candidate");
            terminalExecutionWorkLimit(world,
                                       *candidate,
                                       {cursor.agent(),
                                        *plan.constraint(),
                                        plan.clearanceRadius(),
                                        offset,
                                        endpoint,
                                        settings.tracking.arrivalTolerance},
                                       workers,
                                       *memory,
                                       time);
            applyTerminalSequence(world,
                                  scenario,
                                  cursor,
                                  offset,
                                  endpoint,
                                  settings.tracking.arrivalTolerance,
                                  setup.ticks,
                                  *candidate,
                                  workers,
                                  *memory,
                                  work);
            const auto final =
                cursor.update({world.state().position - offset, {}, {}}, scenario.timeStep);
            require(final.valid && final.reachedPathEnd,
                    "the original short route also observes its ordered terminal region");
        });
}
inline void terminalSequenceSubstitution(float scale, bool reverse) {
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
            const auto goal = source.position - offset + Vec3{reverse ? -.1F : .1F, 0, 0} * scale;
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
            const auto requirement = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(requirement.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            PhysicsBranchWork work{2 * scenario.maximumSteps * 20000};
            const auto time = float(setup.ticks) * scenario.timeStep;
            const auto speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            const PhysicsVelocitySequence sequence{map, {}, {}, 8, 64, scenario.timeStep};
            const GroundTerminalInput input{cursor.agent(),
                                            *plan.constraint(),
                                            plan.clearanceRadius(),
                                            offset,
                                            endpoint,
                                            settings.tracking.arrivalTolerance,
                                            {},
                                            1};
            auto probe = std::make_shared<SequenceFixtureProbe>();
            std::optional<GroundTerminalCandidate<ReadOnlyTerminalSequence>> retained;
            {
                PhysicsWorldAttempt attempt{world, workers, *memory, work, 16384, 0, time};
                const auto before = work.used();
                const auto baseline = prepareGroundTerminal(attempt.preview(), input, sequence);
                const auto baselineWork = work.used() - before;
                {
                    auto temporary = sequence;
                    const OpaqueTerminalSequence prototype{
                        temporary, probe, SequenceFixtureFault::none};
                    const auto start = work.used();
                    const auto substituted =
                        prepareGroundTerminal(attempt.preview(), input, prototype);
                    require(
                        baseline.certificate.accepted() && substituted.certificate.accepted()
                            && baseline.evaluations == substituted.evaluations
                            && work.used() - start == baselineWork,
                        "opaque preparation preserves accepted results and charged backend work");
                    retained.emplace(GroundTerminalCandidate<ReadOnlyTerminalSequence>{
                        ReadOnlyTerminalSequence{substituted.sequence},
                        substituted.certificate,
                        substituted.evaluations});
                    temporary.approachSteps = 0;
                }
                require(retained->sequence.size() == sequence.size()
                            && retained->sequence.interval() == sequence.interval(),
                        "owned sequence survives its settings and producing prototype");
                for (std::size_t i = 0; i < sequence.size(); ++i)
                    require(retained->sequence.at(i) == baseline.sequence.at(i),
                            "substitution keeps every actual command, not just its certificate");
                const auto failure = [&]<class Error>(const auto& operation,
                                                      std::size_t expectedWork) {
                    const auto start = work.used();
                    bool caught{};
                    try {
                        static_cast<void>(operation());
                    } catch (const Error&) {
                        caught = true;
                    }
                    require(
                        caught && work.used() - start == expectedWork
                            && sameInputState(world.state(), source)
                            && !attempt.applicationConsumed(),
                        "sequence refusal/exception preserves original type, work and live source");
                };
                const auto preparation = [&](SequenceFixtureFault fault) {
                    return [&, fault] {
                        return prepareGroundTerminal(
                            attempt.preview(),
                            input,
                            OpaqueTerminalSequence{sequence, probe, fault});
                    };
                };
                failure.template operator()<std::invalid_argument>(
                    preparation(SequenceFixtureFault::invalid), 0);
                failure.template operator()<SequenceFixtureFailure>(
                    preparation(SequenceFixtureFault::construction), 0);
                failure.template operator()<SequenceFixtureFailure>(
                    preparation(SequenceFixtureFault::request), 1);
                GroundTerminalExecution truncated{*retained, retained->sequence.size() - 1};
                GroundContinuationPolicy policy{cursor.agent(),
                                                *plan.constraint(),
                                                plan.clearanceRadius(),
                                                offset,
                                                endpoint,
                                                settings.tracking.arrivalTolerance};
                const GroundTerminalCandidate<ReadOnlyTerminalSequence> failing{
                    ReadOnlyTerminalSequence{OpaqueTerminalSequence{
                        baseline.sequence, probe, SequenceFixtureFault::request}},
                    baseline.certificate,
                    baseline.evaluations};
                GroundTerminalExecution failed{failing, failing.sequence.size()};
                failure.template operator()<SequenceFixtureFailure>(
                    [&] {
                        return failed.step(
                            attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
                    },
                    1);
                const auto failedWork = work.used(), failedRequests = probe->requests;
                const auto repeated = failed.step(
                    attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
                require(
                    failed.phase() == GroundTerminalPhase::refused
                        && repeated.status == GroundTerminalStepStatus::unavailable
                        && !repeated.application && work.used() == failedWork
                        && probe->requests == failedRequests,
                    "command exception permanently refuses execution before any live application");
                const auto horizonWork = work.used(), horizonRequests = probe->requests;
                for (int i = 0; i < 2; ++i) {
                    const auto result = truncated.step(
                        attempt, world, policy, {}, PhysicsApplicationPermission::permitted);
                    require(
                        result.status == GroundTerminalStepStatus::horizonRejected
                            && !result.application && work.used() == horizonWork
                            && probe->requests == horizonRequests,
                        "refused generic execution never reads commands, recaptures or retries");
                }
            }
            require(sameInputState(world.state(), source),
                    "preparation and faults never advance the live World");
            applyTerminalSequence(world,
                                  scenario,
                                  cursor,
                                  offset,
                                  endpoint,
                                  settings.tracking.arrivalTolerance,
                                  setup.ticks,
                                  *retained,
                                  workers,
                                  *memory,
                                  work);
            require(world.state().velocity == Vec3{} && probe->requests > 0,
                    "read-only sequence executes after its prototype and producing attempt die");
        });
}
inline void groundTerminalContracts() {
    terminalFamilyContracts();
    std::cout << "ground_terminal_contract_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true})
            for (bool reverse : {false, true})
                for (auto mode : {TerminalCase::apply,
                                  TerminalCase::denied,
                                  TerminalCase::stale,
                                  TerminalCase::quota,
                                  TerminalCase::outside,
                                  TerminalCase::failedReceipt,
                                  TerminalCase::postUpdateThrow,
                                  TerminalCase::mismatchedReceipt})
                    terminalCase(scale, turn, reverse, mode);
    std::cout << "ground_terminal_contract variants=96 applied_steps=864 fault_updates=36\n";
    std::cout << "ground_terminal_sequence_begin\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            terminalSequenceSubstitution(scale, reverse);
    std::cout << "ground_terminal_sequence variants=6 substitutions=6 invalid=6 factory_errors=6 "
                 "command_errors=6 execution_errors=6 horizons=6\n";
}
} // namespace rgn::test_lab::test::ground
