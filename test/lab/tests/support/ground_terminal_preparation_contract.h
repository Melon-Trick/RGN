#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <tuple>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/command_sequence_choice.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_continuation.h"
#include "ground_goal_contract.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_linear_contract.h"
#include "ground_terminal_preparation.h"
#include "ground_terminal_sequence.h"
#include "ground_terminal_sequence_fixture.h"
#include "ground_tracking_continuation_contract.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
struct TerminalFamilyEvents {
    mutable std::array<GroundTerminalFamilyAssessment, 2> facts{};
    mutable std::size_t count{};
    void operator()(const GroundTerminalFamilyAssessment& event) const {
        require(count < facts.size(), "one completed assessment per visited family");
        facts[count++] = event;
    }
};
struct TerminalFamilyObserverFailure {};
using RepeatedTerminalChoice =
    physics_detail::PhysicsSequenceChoice<PhysicsVelocitySequence, PhysicsVelocitySequence>;
static_assert(physics_detail::PhysicsCommandSequence<RepeatedTerminalChoice>);
static_assert(!physics_detail::PhysicsControlSequence<RepeatedTerminalChoice>);

template <class Error, class Operation>
inline void requireFamilyError(physics_detail::PhysicsBranchWork& work,
                               std::size_t expectedWork,
                               const Operation& operation) {
    const auto before = work.used();
    bool caught{};
    try {
        static_cast<void>(operation());
    } catch (const Error&) {
        caught = true;
    }
    require(caught && work.used() - before == expectedWork,
            "family preparation preserves original error type and cumulative charged work");
}

inline GroundTerminalCandidate<RepeatedTerminalChoice>
terminalFamilySelection(physics_detail::PhysicsWorldAttempt& attempt,
                        PhysicsWorld& world,
                        physics_detail::PhysicsBranchWork& work,
                        const GroundTerminalInput& input,
                        const PhysicsVelocitySequence& good,
                        const PhysicsVelocitySequence& bad) {
    const auto before = work.used();
    const auto baseline = prepareGroundTerminal(attempt.preview(), input, good);
    const auto goodWork = work.used() - before;
    require(baseline.certificate.accepted(), "moving fixture has a full certified sequence");
    auto probe = std::make_shared<SequenceFixtureProbe>();
    const OpaqueTerminalSequence unreachable{good, probe, SequenceFixtureFault::construction};
    TerminalFamilyEvents events;
    const auto start = work.used();
    const auto first = prepareFirstCertifiedGroundTerminal(
        attempt.preview(), input, std::tuple{good, unreachable}, events);
    require(first.certificate.accepted() && first.sequence.familyIndex() == 0 && events.count == 1
                && events.facts[0].familyIndex == 0 && events.facts[0].certificate.accepted()
                && probe->requests == 0 && first.evaluations == baseline.evaluations
                && work.used() - start == goodWork,
            "first certificate short-circuits later factories without extra backend work");
    for (std::size_t i = 0; i < good.size(); ++i)
        require(first.sequence.at(i) == baseline.sequence.at(i),
                "ordered composition preserves every already accepted command");

    const auto rejectedStart = work.used();
    const auto rejected = prepareGroundTerminal(attempt.preview(), input, bad);
    const auto badWork = work.used() - rejectedStart;
    require(!rejected.certificate.accepted(), "stationary requests cannot reach the moving goal");
    events = {};
    const auto allStart = work.used();
    const auto all =
        prepareFirstCertifiedGroundTerminal(attempt.preview(), input, std::tuple{bad, bad}, events);
    require(
        !all.certificate.accepted() && all.sequence.familyIndex() == 0
            && all.certificate.failure == rejected.certificate.failure && events.count == 2
            && events.facts[0].familyIndex == 0 && events.facts[1].familyIndex == 1
            && !events.facts[0].certificate.accepted() && !events.facts[1].certificate.accepted()
            && all.evaluations == 2 * rejected.evaluations && work.used() - allStart == 2 * badWork,
        "all refusals preserve the first cause and account for both same-type families");
    GroundTerminalExecution refused{all, all.sequence.size()};
    GroundContinuationPolicy policy{
        input.agent, input.support, input.clearance, input.offset, input.goal, input.tolerance};
    const auto used = work.used();
    for (std::size_t i = 0; i < 2; ++i) {
        const auto result = refused.step(attempt,
                                         world,
                                         policy,
                                         input.acceleration,
                                         physics_detail::PhysicsApplicationPermission::permitted);
        require(result.status == GroundTerminalStepStatus::certificateRejected
                    && !result.application && work.used() == used,
                "failed candidate composition cannot grant an apply or retry");
    }

    events = {};
    const auto secondStart = work.used();
    const auto second = prepareFirstCertifiedGroundTerminal(
        attempt.preview(), input, std::tuple{bad, good}, events);
    require(second.certificate.accepted() && second.sequence.familyIndex() == 1 && events.count == 2
                && events.facts[0].familyIndex == 0 && events.facts[1].familyIndex == 1
                && events.facts[0].certificate.failure == rejected.certificate.failure
                && events.facts[1].certificate.accepted()
                && events.facts[0].cumulativeEvaluations == rejected.evaluations
                && events.facts[1].cumulativeEvaluations == second.evaluations
                && second.evaluations == rejected.evaluations + baseline.evaluations
                && work.used() - secondStart == badWork + goodWork,
            "later full certificate is selected with ordered owned events and cumulative work");
    return second;
}

inline void terminalFamilyErrors(physics_detail::PhysicsWorldAttempt& attempt,
                                 physics_detail::PhysicsBranchWork& work,
                                 const GroundTerminalInput& input,
                                 const PhysicsVelocitySequence& good,
                                 const PhysicsVelocitySequence& bad) {
    TerminalFamilyEvents events;
    for (bool invalid : {false, true}) {
        auto changed = good;
        if (invalid)
            changed.stepInterval = 0;
        else
            --changed.approachSteps;
        requireFamilyError<std::invalid_argument>(work, 0, [&] {
            return prepareFirstCertifiedGroundTerminal(
                attempt.preview(), input, std::tuple{good, changed}, events);
        });
        require(events.count == 0, "invalid/mismatched grids refuse before any assessment");
    }
    auto probe = std::make_shared<SequenceFixtureProbe>();
    const auto fault = [&](SequenceFixtureFault mode) {
        return prepareFirstCertifiedGroundTerminal(
            attempt.preview(),
            input,
            std::tuple{OpaqueTerminalSequence{good, probe, mode}, good},
            events);
    };
    requireFamilyError<SequenceFixtureFailure>(
        work, 0, [&] { return fault(SequenceFixtureFault::construction); });
    requireFamilyError<SequenceFixtureFailure>(
        work, 1, [&] { return fault(SequenceFixtureFault::request); });
    require(events.count == 0, "factory/command errors never invent completed assessments");
    const auto before = work.used();
    const auto rejected = prepareGroundTerminal(attempt.preview(), input, bad);
    const auto badWork = work.used() - before;
    require(!rejected.certificate.accepted(), "observer fault follows a real rejected assessment");
    const auto stop = [&](const GroundTerminalFamilyAssessment& event) {
        events(event);
        throw TerminalFamilyObserverFailure{};
    };
    requireFamilyError<TerminalFamilyObserverFailure>(work, badWork, [&] {
        return prepareFirstCertifiedGroundTerminal(
            attempt.preview(), input, std::tuple{bad, good}, stop);
    });
    require(events.count == 1 && events.facts[0].familyIndex == 0,
            "observer failure stops before the second family without refunding first work");
}

inline void terminalFamilyCase(float scale, bool reverse) {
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
            // Outside the .2*scale goal radius, but inside the reach of eight
            // steps under this fixture's jerk-limited initial velocity jump.
            // The actual whole-sequence certificate, not this bound, must pass.
            const auto goal = source.position - offset + Vec3{reverse ? -.24F : .24F, 0, 0} * scale;
            std::ostringstream trace;
            AttemptJourney journey{
                scenario,
                settings,
                engine,
                agent,
                world,
                offset,
                trace,
                physics_detail::PhysicsBranchWork{2 * scenario.maximumSteps * 20000}};
            auto cursor = journey.controller(goal);
            const auto& plan = *cursor.motionPlan();
            const auto endpoint = plan.path().points.back().position;
            const auto requirement =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(requirement.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            physics_detail::PhysicsBranchWork work{2 * scenario.maximumSteps * 20000};
            const auto speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            const PhysicsVelocitySequence good{map, {}, {}, 8, 64, scenario.timeStep};
            auto bad = good;
            bad.map = {};
            const GroundTerminalInput input{cursor.agent(),
                                            *plan.constraint(),
                                            plan.clearanceRadius(),
                                            offset,
                                            endpoint,
                                            settings.tracking.arrivalTolerance,
                                            {},
                                            1};
            const auto time = float(setup.ticks) * scenario.timeStep;
            std::optional<GroundTerminalCandidate<RepeatedTerminalChoice>> retained;
            {
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, work, 16384, 0, time};
                retained.emplace(terminalFamilySelection(attempt, world, work, input, good, bad));
                terminalFamilyErrors(attempt, work, input, good, bad);
                require(sameInputState(world.state(), source) && !attempt.applicationConsumed(),
                        "all preparation/events leave source and application permission untouched");
            }
            {
                physics_detail::PhysicsBranchWork limited{8};
                physics_detail::PhysicsWorldAttempt attempt{
                    world, workers, *memory, limited, 16384, 0, time};
                TerminalFamilyEvents events;
                bool refused{};
                try {
                    static_cast<void>(prepareFirstCertifiedGroundTerminal(
                        attempt.preview(), input, std::tuple{bad, good}, events));
                } catch (const physics_detail::PhysicsRolloutError& failure) {
                    refused = failure.cause == physics_detail::PhysicsBranchFailure::workLimit;
                }
                require(refused && limited.used() == 8 && events.count == 0
                            && sameInputState(world.state(), source)
                            && !attempt.applicationConsumed(),
                        "explicit exhausted ledger stops before assessment without another family");
            }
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
            require(retained->sequence.familyIndex() == 1,
                    "selected same-type alternative survives its tuple and producing attempt");
        });
}

inline void terminalSampleSelection(float scale, float sign) {
    NavigationAgentProfile agent;
    const TerminalSelectionSupport support;
    const GroundTerminalInput input{agent, support, 0, {}, {}, scale, {}, 1};
    const physics_detail::VelocityControlMap map{{{Vec3{sign * scale, 0, 0}}}};
    NavigationMotionControl previous;
    previous.throttle = .5F;
    const PhysicsVelocitySequence prototype{map, previous, {}, 1, 1, 1};
    for (auto kind : {TerminalSelectionCase::mixed,
                      TerminalSelectionCase::allRest,
                      TerminalSelectionCase::noRest}) {
        physics_detail::PhysicsBranchWork work{20000};
        TerminalSelectionBranch branch{work, scale, sign, kind};
        const auto result = prepareGroundTerminal(branch, input, prototype);
        require(result.certificate.accepted() == (kind != TerminalSelectionCase::noRest),
                "a sampled full certificate survives a closer moving endpoint");
        require(branch.restarts == result.evaluations && branch.steps == 2 * result.evaluations
                    && work.used() == 3 * result.evaluations
                    && branch.firstRequest == result.sequence.at(0)
                    && branch.stopped == result.certificate.accepted(),
                "returned selection is independently replayed with cumulative exact work");
        require(kind != TerminalSelectionCase::allRest || result.sequence.control().throttle == 0,
                "an already certified distance selection keeps its original tie choice");
    }
    physics_detail::PhysicsBranchWork immutableWork{20000};
    TerminalSelectionBranch immutable{immutableWork, scale, sign, TerminalSelectionCase::mixed};
    const OpaqueTerminalSequence nonassignable{
        prototype, std::make_shared<SequenceFixtureProbe>(), SequenceFixtureFault::none};
    const auto substituted = prepareGroundTerminal(immutable, input, nonassignable);
    require(substituted.certificate.accepted()
                && immutable.firstRequest == substituted.sequence.at(0),
            "certificate preference preserves copy-only sequence substitutability");
    physics_detail::PhysicsBranchWork limited{3};
    TerminalSelectionBranch exhausted{limited, scale, sign, TerminalSelectionCase::mixed};
    requireFamilyError<physics_detail::PhysicsRolloutError>(
        limited, 3, [&] { return prepareGroundTerminal(exhausted, input, prototype); });
    physics_detail::PhysicsBranchWork work{20000};
    TerminalSelectionBranch throwing{work, scale, sign, TerminalSelectionCase::throwing};
    requireFamilyError<SequenceFixtureFailure>(
        work, 4, [&] { return prepareGroundTerminal(throwing, input, prototype); });
}

inline Vec3 clampedReference(const ClampedVelocitySequence& sequence, std::size_t index) {
    if (index >= sequence.value.approachSteps)
        return sequence.value.restingRequest;
    const double s = double(index + 1) / double(sequence.value.approachSteps);
    const double s2 = s * s;
    const double s3 = s2 * s;
    const double duration = double(sequence.value.approachSteps) * double(sequence.interval());
    const auto interior = sequence.value.map.request(sequence.control());
    Vec3 result;
    for (auto field : {&Vec3::x, &Vec3::y, &Vec3::z})
        result.*field =
            float(double(sequence.sourceVelocity.*field) * (2 * s3 - 3 * s2 + 1)
                  + double(sequence.sourceAcceleration.*field) * (s3 - 2 * s2 + s) * duration
                  + double(sequence.value.restingRequest.*field) * (-2 * s3 + 3 * s2)
                  + double(interior.*field) * 16 * s2 * (1 - s) * (1 - s));
    return result;
}

inline void clampedValueCase(float scale, float sign, std::size_t approach) {
    const physics_detail::VelocityControlMap map{
        {{Vec3{scale, 0, 0}, {}, Vec3{0, scale, 0}, {}, {}, {}, Vec3{0, 0, scale}}}};
    NavigationMotionControl control;
    control.throttle = .25F * sign;
    control.steering = -.125F;
    control.lift = .5F;
    const ClampedVelocitySequence sequence{
        {map, control, Vec3{.125F, -.25F, .0625F} * scale, approach, 4, 1.F / 64},
        Vec3{.5F * sign, -.25F, .125F} * scale,
        Vec3{2 * sign, -4, 1} * scale};
    require(sequence.valid(), "explicit source-clamped command value is valid");
    for (std::size_t i = 0; i < sequence.size(); ++i)
        require(sequence.at(i) == clampedReference(sequence, i),
                "dyadic fixtures equal independently expanded Hermite and interior basis");
    const auto rotate = [](Vec3 value) { return Vec3{-value.y, value.x, value.z}; };
    auto rotated = sequence;
    for (auto& coefficient : rotated.value.map.coefficients)
        coefficient = rotate(coefficient);
    rotated.value.restingRequest = rotate(sequence.value.restingRequest);
    rotated.sourceVelocity = rotate(sequence.sourceVelocity);
    rotated.sourceAcceleration = rotate(sequence.sourceAcceleration);
    for (std::size_t i = 0; i < sequence.size(); ++i)
        require(rotated.at(i) == rotate(sequence.at(i)),
                "profile is covariant under a rigid rotation of the velocity frame");
    control.throttle = -.5F * sign;
    const auto changed = sequence.withControl(control);
    require(changed.valid() && changed.size() == sequence.size()
                && changed.interval() == sequence.interval()
                && changed.sourceVelocity == sequence.sourceVelocity
                && changed.sourceAcceleration == sequence.sourceAcceleration
                && sequence.control().throttle == .25F * sign,
            "substitution owns its control and keeps the source and explicit grid");
    require(changed.at(approach - 1) == sequence.value.restingRequest
                && changed.at(changed.size() - 1) == sequence.value.restingRequest,
            "control adjustment cannot change the exact terminal approach/rest requests");
    if (approach > 1)
        require(changed.at(0) != sequence.at(0), "interior control retains a real adjustment");
    auto invalid = sequence;
    invalid.sourceVelocity.x = std::numeric_limits<float>::infinity();
    require(!invalid.valid(), "nonfinite observed source refuses");
    invalid = sequence;
    invalid.sourceAcceleration.z = std::numeric_limits<float>::quiet_NaN();
    require(!invalid.valid(), "nonfinite observed derivative refuses");
    invalid = sequence;
    invalid.value.approachSteps = 0;
    require(!invalid.valid(), "empty approach refuses before command sampling");
    invalid = sequence;
    invalid.value.stepInterval = 0;
    require(!invalid.valid(), "empty interval refuses without a hidden duration");
    invalid.value.approachSteps = 2;
    invalid.value.stepInterval = std::numeric_limits<float>::max();
    require(!invalid.valid(), "unrepresentable profile duration refuses");
}

static_assert(!std::constructible_from<GroundTerminalExecution<PhysicsVelocitySequence>,
                                       GroundStoppingCandidate<PhysicsVelocitySequence>,
                                       std::size_t>);

inline void stoppingPurposeCase(float scale, bool reverse) {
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
            auto setup = restingSource(world, scenario);
            setup.previous = world.state().velocity;
            const Vec3 request{(reverse ? -1.F : 1.F) * scale / 32, 0, 0};
            require(world
                        .stepWithReceipt(
                            request, float(setup.ticks) * scenario.timeStep, scenario.timeStep)
                        .succeeded(),
                    "real moving stopping setup");
            ++setup.ticks;
            const auto source = world.state();
            require(source.velocity != Vec3{}, "stopping preparation starts from actual motion");
            std::ostringstream trace;
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   physics_detail::PhysicsBranchWork{20000}};
            auto cursor = journey.controller(scenario.agent.goal);
            const auto& plan = *cursor.motionPlan();
            const auto endpoint = plan.path().points.back().position;
            const auto requirement =
                physics_detail::PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(requirement.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            physics_detail::PhysicsBranchWork work{2 * scenario.maximumSteps * 20000};
            const auto acceleration = (source.velocity - setup.previous) / scenario.timeStep;
            const float speed = scenario.agent.maximumSpeed;
            const physics_detail::VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            std::optional<GroundStoppingCandidate<PhysicsVelocitySequence>> retained;
            {
                physics_detail::PhysicsWorldAttempt attempt{world,
                                                            workers,
                                                            *memory,
                                                            work,
                                                            16384,
                                                            0,
                                                            float(setup.ticks) * scenario.timeStep};
                const GroundSequenceInput input{cursor.agent(),
                                                *plan.constraint(),
                                                plan.clearanceRadius(),
                                                offset,
                                                acceleration,
                                                1};
                const PhysicsVelocitySequence prototype{map, {}, {}, 8, 64, scenario.timeStep};
                const auto before = work.used();
                retained.emplace(prepareGroundStopping(attempt.preview(), input, prototype));
                require(
                    retained->certificate.accepted() && retained->certificate.last
                        && retained->certificate.last->observation.velocity == Vec3{}
                        && retained->certificate.finalAcceleration == Vec3{}
                        && work.used() - before == retained->evaluations * (prototype.size() + 1)
                        && sameInputState(world.state(), source) && !attempt.applicationConsumed(),
                    "rest purpose uses whole physical search with exact work and no application");
                GroundContinuationPolicy arrival{cursor.agent(),
                                                 *plan.constraint(),
                                                 plan.clearanceRadius(),
                                                 offset,
                                                 endpoint,
                                                 settings.tracking.arrivalTolerance};
                const auto notArrival = physics_detail::certifyPhysicsContinuation(
                    attempt.preview(),
                    source,
                    acceleration,
                    retained->sequence.size(),
                    retained->sequence.interval(),
                    [&](std::size_t i) { return retained->sequence.at(i); },
                    arrival);
                require(!notArrival.accepted()
                            && notArrival.failure
                                   == physics_detail::PhysicsContinuationFailure::terminal
                            && sameInputState(notArrival.last->observation,
                                              retained->certificate.last->observation),
                        "same exact supported stopping response outside the goal is never arrival");
                auto invalid = input;
                invalid.sweeps = 0;
                requireFamilyError<std::invalid_argument>(work, 0, [&] {
                    return prepareGroundStopping(attempt.preview(), invalid, prototype);
                });
            }
            GroundTerminalExecution execution{*retained, retained->sequence.size()};
            auto previous = setup.previous;
            for (std::size_t i = 0; i < retained->sequence.size(); ++i) {
                const auto before = world.state();
                physics_detail::PhysicsWorldAttempt attempt{world,
                                                            workers,
                                                            *memory,
                                                            work,
                                                            16384,
                                                            0,
                                                            float(setup.ticks + i)
                                                                * scenario.timeStep};
                GroundStoppingPolicy policy{
                    {cursor.agent(), *plan.constraint(), plan.clearanceRadius(), offset},
                    GroundRestRule{}};
                const auto result =
                    execution.step(attempt,
                                   world,
                                   policy,
                                   (before.velocity - previous) / scenario.timeStep,
                                   physics_detail::PhysicsApplicationPermission::permitted);
                require(result.succeeded() && result.physics() && result.physics()->succeeded()
                            && result.certificate.accepted() && attempt.applicationConsumed(),
                        "owned stopping sequence rechecks its whole suffix before each sole real "
                        "update");
                previous = before.velocity;
            }
            require(execution.phase() == GroundTerminalPhase::completed
                        && world.state().velocity == Vec3{} && previous == Vec3{}
                        && distance(world.state().position - offset, endpoint)
                               > settings.tracking.arrivalTolerance,
                    "72 actual acknowledgements reach physical rest away from the destination");
        });
}

inline void terminalFamilyContracts() {
    trackingContinuationContracts();
    std::cout << "ground_terminal_preparation_begin\n";
    linearSequenceContracts();
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (std::size_t approach : {1U, 2U, 8U})
                clampedValueCase(scale, sign, approach);
    std::cout << "clamped_sequence_contract variants=18 categories=5\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true}) {
            terminalSampleSelection(scale, reverse ? -1.F : 1.F);
            terminalFamilyCase(scale, reverse);
        }
    std::cout << "terminal_sample_selection variants=6 categories=5\n";
    for (float scale : {.5F, 1.F, 2.F})
        for (bool reverse : {false, true})
            stoppingPurposeCase(scale, reverse);
    std::cout << "ground_stopping_purpose variants=6 categories=5 applied_steps=432\n";
    std::cout << "ground_terminal_preparation variants=6 categories=5 applied_steps=432"
              << " choice_bytes=" << sizeof(AttemptJourney::TerminalSequence)
              << " constant_bytes=" << sizeof(PhysicsVelocitySequence)
              << " event_bytes=" << sizeof(GroundTerminalFamilyAssessment) << '\n';
    std::cout << "ground_terminal_preparation_end\n";
}
} // namespace rgn::test_lab::test::ground
