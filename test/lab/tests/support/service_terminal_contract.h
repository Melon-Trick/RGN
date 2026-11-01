#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <variant>
#include <vector>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_continuation.h"
#include "ground_goal_contract.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_driven.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_sequence.h"
#include "ground_world_fixture.h"
#include "physical_preparation_contract.h"
#include "service_capture_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::service_terminal {
using namespace physics_detail;
using namespace ground;
using Sequence = PhysicsVelocitySequence;
using Candidate = GroundTerminalCandidate<Sequence>;
using Execution = GroundTerminalExecution<Sequence>;
enum class Outcome {
    complete,
    reservationRefusal,
    staleApplication,
    sourceMismatch,
    unrepresentable
};

struct Context {
    AttemptJourney& journey;
    service_capture::Session& session;
    MovementController& reference;
    const IPhysicsWorkerAdmission& workers;
    const RetainedMemoryBudget& memory;
    const Candidate& candidate;
    const VelocityControlMap& map;
    std::shared_ptr<NavigationReservations> reservation;
    std::size_t setup;
    Vec3 endpoint, previous;
    NavigationMotionControl control;
    float scale;
    bool late;
    GroundContinuationPolicy policy() const {
        const auto& plan = *reference.motionPlan();
        return {reference.agent(),
                *plan.constraint(),
                plan.clearanceRadius(),
                journey.offset,
                endpoint,
                journey.settings.tracking.arrivalTolerance};
    }
};

// Independent fixture forecast, fixed BEFORE any Service frame. O(H) owned
// points for the configured H-command sequence; this explicit reference replay
// pays the SAME parent ledger. No World application or per-frame tube renewal.
inline std::shared_ptr<NavigationReservations> reserveReference(PhysicsWorldAttempt& attempt,
                                                                const Candidate& candidate,
                                                                const Scenario& scenario,
                                                                float time,
                                                                float scale,
                                                                Outcome outcome) {
    const auto source = attempt.preview().linearSource();
    require(bool(source), "terminal reference starts from the same closed linear capture");
    const auto lane = outcome == Outcome::reservationRefusal ? Vec3{0, scale, 0} : Vec3{};
    std::vector<NavigationTimedPoint> points;
    points.reserve(candidate.sequence.size() + 1);
    points.push_back({source->observation.position + lane, double(time)});
    const auto replay = replayPhysicsBranch(
        attempt.preview(),
        candidate.sequence.size(),
        candidate.sequence.interval(),
        [&](std::size_t index) { return candidate.sequence.at(index); },
        [&](std::size_t index, const PhysicsStepResult& receipt) {
            require(receipt.succeeded(), "independent full reservation forecast succeeds");
            points.push_back(
                {receipt.observation.position + lane,
                 double(time) + double(index + 1) * double(candidate.sequence.interval())});
        });
    require(replay.succeeded && points.size() == candidate.sequence.size() + 1,
            "whole reservation has every commanded sample before execution");
    NavigationReservationSettings settings;
    settings.maximumAgents = 1;
    settings.maximumPoints = points.size();
    auto table = std::make_shared<NavigationReservations>(settings);
    const auto radius = scenario.agent.radius + scenario.agent.halfHeight;
    require(table->advance(1, double(time)) == ReservationStatus::success
                && table->reserve(1, 1, radius, points).status == ReservationStatus::success,
            "entire physical reference tube reserved once without radius underapproximation");
    return table;
}

inline void acknowledged(Context& f,
                         Execution& execution,
                         Execution::PreparedStep<PhysicsWorldAttempt>& step,
                         PhysicsWorldAttempt& attempt,
                         const NavigationServiceOutput& output,
                         const PhysicsState& source,
                         std::size_t index) {
    const auto result = step.apply(f.journey.world, PhysicsApplicationPermission::permitted);
    require(result.succeeded() && result.physics() && attempt.applicationConsumed()
                && attempt.acknowledgedSource() && execution.consumed() == index + 1,
            "one actual application acknowledges the same certified terminal command");
    const auto& actual = result.physics()->observation;
    require(sameInputState(actual, result.certificate.first->observation)
                && actual.position - f.journey.offset
                       == output.driven->next.motion.state.transform.translation
                && actual.velocity == output.driven->next.motion.state.linearVelocity,
            "Service logical proposal and actual first receipt are exactly the same response");
    require((actual.velocity - source.velocity) / f.journey.scenario.timeStep
                == output.driven->next.observedAcceleration,
            "observed derivative belongs to actual physics, not an actuator request");
    f.previous = source.velocity;
    f.control = output.driven->next.control;
    const auto work = f.journey.work.used();
    const auto state = f.journey.world.state();
    require(!step.apply(f.journey.world, PhysicsApplicationPermission::permitted).application
                && f.journey.work.used() == work && sameInputState(state, f.journey.world.state()),
            "consumed terminal lease cannot replay an application or receipt");
}

using Prepared = Execution::PreparedStep<PhysicsWorldAttempt>;
struct Publication {
    std::optional<NavigationServiceOutput> output;
    std::optional<NavigationDrivenStepReceipt> receipt;
    bool mismatch{};
};
inline Publication publish(Context& f,
                           const Prepared& step,
                           NavigationDrivenState observed,
                           Outcome outcome,
                           bool wrongInterval) {
    auto map = f.map;
    if (outcome == Outcome::unrepresentable)
        map.coefficients = {};
    GroundTerminalDrivenPreparation captured{step, map, f.journey.offset};
    physical_preparation::CountedPreparation producer{captured};
    const auto settings = f.journey.dynamics();
    require(!settings.parkingEnabled, "test never promises indefinite host parking");
    auto interval = f.journey.scenario.timeStep;
    if (outcome == Outcome::sourceMismatch) {
        if (wrongInterval)
            interval *= 2;
        else
            observed.observedAcceleration += Vec3{f.scale, 0, 0};
    }
    const engine_detail::ServiceDrivenPreparation input{&producer, settings, observed};
    Publication result{
        std::nullopt,
        NavigationDrivenStepReceipt{NavigationDrivenStepOrigin::hostParking, std::nullopt},
        false};
    const auto work = f.journey.work.used();
    try {
        result.output = engine_detail::ServiceUpdate::update(f.session.service,
                                                             f.session.agent,
                                                             observed.movementState(),
                                                             interval,
                                                             &input,
                                                             nullptr,
                                                             &result.receipt);
    } catch (const std::invalid_argument&) {
        result.mismatch = true;
    }
    require(producer.calls == 1 && f.journey.work.used() == work,
            "one producer call spends no second physics evaluation");
    require(result.mismatch == (outcome == Outcome::sourceMismatch),
            "only the original source/grid mismatch throws");
    require(!captured.valid(),
            "one producer invocation consumes its claim before all native callbacks");
    return result;
}
inline void rejected(Context& f,
                     const Prepared& step,
                     const PhysicsWorldAttempt& attempt,
                     const Publication& publication,
                     Outcome outcome) {
    const auto status = f.session.service.reservationExecutionStatus(f.session.agent);
    require(publication.output && !publication.output->movement.valid && !publication.receipt
                && !attempt.acknowledgedSource(),
            "rejected terminal candidate publishes neither movement nor physical acknowledgement");
    require(status
                && status->status
                       == (outcome == Outcome::reservationRefusal
                               ? (f.late ? ReservationStatus::stale : ReservationStatus::conflict)
                               : ReservationStatus::invalidRequest),
            "original reservation or unrepresentable-command cause retained");
    require(publication.output->driven
                && publication.output->driven->modelSteps
                       == step.result().certificate.replay.written,
            "rejection retains the already spent complete replay count");
}
inline void admitted(const Context& f, const Prepared& step, const Publication& publication) {
    const auto& output = publication.output;
    const auto& receipt = publication.receipt;
    require(output && output->movement.valid && output->driven && receipt
                && receipt->origin == NavigationDrivenStepOrigin::model
                && receipt->constraint == f.reference.motionPlan()->constraintStamp(),
            "Service publishes the exact terrain and computational provenance of the sequence");
    require(output->state == NavigationServiceState::followingPath
                && !output->movement.reachedPathEnd
                && output->driven->status == NavigationDrivenStatus::advanced
                && output->driven->modelSteps == step.result().certificate.replay.written,
            "finite terminal forecast stays advanced without fabricating host parking or logical "
            "arrival");
    require(f.map.request(output->driven->next.control) == step.command()->velocity,
            "normalized publication encodes the exact raw command that the lease will apply");
}
inline void
stale(Context& f, Prepared& step, PhysicsWorldAttempt& attempt, const PhysicsState& source) {
    require(f.journey.world.allowSleeping(true),
            "explicit host mutation after logical publication");
    const auto result = step.apply(f.journey.world, PhysicsApplicationPermission::permitted);
    const auto* cause =
        result.application ? std::get_if<PhysicsBranchFailure>(&*result.application) : nullptr;
    require(cause && *cause == PhysicsBranchFailure::staleSource && !result.succeeded()
                && !attempt.acknowledgedSource() && sameInputState(source, f.journey.world.state()),
            "Service publication cannot bypass live source admission or acknowledge a refused "
            "World update");
}
inline bool
frame(Context& f, Execution& execution, Outcome outcome, bool wrongInterval, std::size_t index) {
    const auto source = f.journey.world.state();
    const float interval = f.journey.scenario.timeStep;
    const float time = float(f.setup + index) * interval;
    PhysicsWorldAttempt attempt{
        f.journey.world, f.workers, f.memory, f.journey.work, 16384, 0, time};
    const auto acceleration = (source.velocity - f.previous) / interval;
    auto step = execution.prepare(attempt, f.policy(), acceleration);
    require(step.prepared() && step.command()->sourceAcceleration == acceleration,
            "full replay binds the exact observation derivative without an application");
    NavigationDrivenState observed;
    observed.motion.state = linearMotionState(*step.source(), f.journey.offset);
    observed.observedAcceleration = acceleration;
    observed.control = f.control;
    require(f.reservation->advance(1, double(time)) == ReservationStatus::success,
            "fixed reservation clock follows observed physical intervals");
    if (f.late && outcome == Outcome::reservationRefusal)
        require(f.reservation->advance(2, double(time)) == ReservationStatus::success,
                "explicit host revision invalidation after real motion; no replacement grant");
    const auto publication = publish(f, step, observed, outcome, wrongInterval);
    require(!attempt.applicationConsumed() && sameInputState(source, f.journey.world.state()),
            "logical publication never advances World");
    if (publication.mismatch) {
        require(!publication.receipt, "exception publishes no logical receipt");
        return false;
    }
    if (outcome == Outcome::reservationRefusal || outcome == Outcome::unrepresentable) {
        rejected(f, step, attempt, publication, outcome);
        return false;
    }
    admitted(f, step, publication);
    if (outcome == Outcome::staleApplication) {
        stale(f, step, attempt, source);
        return false;
    }
    acknowledged(f, execution, step, attempt, *publication.output, source, index);
    return true;
}

// Perturb only after an observed moving frame, without a scene/tick selector.
// The existing finite sequence bounds this fixture prefix; no retry or replan.
// One synchronous test-host frame protocol for both preparation placements.
// It owns Native publication then actual application/ack and returns whether a
// frame was consumed successfully. No borrow escapes this serialized call.
// The shared finite journey owns the grant, moving-prefix predicate and terminal
// criteria, so changing preparation cannot silently select another journey.
template <class Frame>
concept TerminalPhysicalFrame = requires(const Frame& apply,
                                         Context& f,
                                         Execution& execution,
                                         Outcome outcome,
                                         bool wrongInterval,
                                         std::size_t index) {
    { apply(f, execution, outcome, wrongInterval, index) } -> std::same_as<bool>;
};

template <TerminalPhysicalFrame Frame>
inline std::size_t movingPrefixWith(Context& f, Execution& execution, const Frame& apply) {
    std::size_t frames{};
    while (frames < f.candidate.sequence.size() && f.journey.world.state().velocity == Vec3{}) {
        require(apply(f, execution, Outcome::complete, false, frames),
                "acknowledged Service prefix precedes the host perturbation");
        ++frames;
    }
    require(frames > 0 && frames < f.candidate.sequence.size()
                && f.journey.world.state().velocity != Vec3{},
            "late refusal witness is actually moving before the rejected frame");
    return frames;
}

template <TerminalPhysicalFrame Frame>
inline std::size_t
executeWith(Context& f, Outcome outcome, bool wrongInterval, const Frame& apply) {
    const auto radius = f.journey.scenario.agent.radius + f.journey.scenario.agent.halfHeight;
    require(f.session.service.setReservationExecution(f.session.agent,
                                                      NavigationReservationExecution{}
                                                          .source(f.reservation)
                                                          .owner(1, 1)
                                                          .body(radius, f.journey.offset)),
            "Service receives the one fixed whole-sequence grant before preparation");
    Execution execution{f.candidate, f.candidate.sequence.size()};
    std::size_t applied{};
    if (outcome == Outcome::complete) {
        for (std::size_t i = 0; i < f.candidate.sequence.size(); ++i)
            applied += apply(f, execution, outcome, wrongInterval, i) ? 1U : 0U;
    } else {
        if (f.late)
            applied = movingPrefixWith(f, execution, apply);
        const auto source = f.journey.world.state();
        require(!apply(f, execution, outcome, wrongInterval, applied)
                    && sameInputState(source, f.journey.world.state()),
                "refused frame cannot erase momentum or update the actual body");
        require((applied > 0) == f.late,
                "only explicit moving-prefix cases already applied navigation frames");
    }
    require(execution.phase()
                == (outcome == Outcome::complete ? GroundTerminalPhase::completed
                                                 : GroundTerminalPhase::refused),
            "only actual acknowledged sequence advances; every rejected lease remains terminal");
    if (outcome == Outcome::complete) {
        const auto state = f.journey.world.state();
        const auto acceleration = (state.velocity - f.previous) / f.journey.scenario.timeStep;
        const auto command =
            f.reference.update({state.position - f.journey.offset, state.velocity, acceleration},
                               f.journey.scenario.timeStep);
        require(applied == f.candidate.sequence.size() && state.velocity == Vec3{}
                    && acceleration == Vec3{} && command.valid && command.reachedPathEnd,
                "entire sequence actually reaches its ordered endpoint at rest through Service "
                "admission");
    }
    return applied;
}

inline std::size_t execute(Context& f, Outcome outcome, bool wrongInterval) {
    return executeWith(f, outcome, wrongInterval, service_terminal::frame);
}

// Synchronous fixture composition; the executor owns its protocol and keeps
// every Context/World borrow inside this callback. No source setup is copied.
template <class Consumer>
inline std::size_t withContext(float scale,
                               bool turn,
                               Outcome outcome,
                               bool wrongInterval,
                               bool late,
                               std::string_view label,
                               const Consumer& consume) {
    return withSourceFixture(
        scale,
        turn,
        turn,
        false,
        SmoothingMode::linear,
        [&](const GroundFixtureSource& buildSource,
            const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto setup = restingSource(world, scenario);
            const auto source = world.state();
            const auto goal = source.position - offset
                              + (turn ? Vec3{0, -.196F * scale, 0} : Vec3{.196F * scale, 0, 0});
            std::ostringstream trace;
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   PhysicsBranchWork{2 * scenario.maximumSteps * 20000}};
            service_capture::Session session{buildSource, settings, source.position - offset, goal};
            auto reference = session.referenceController(settings);
            const auto& plan = *reference.motionPlan();
            const auto endpoint = plan.path().points.back().position;
            const auto needed = PhysicsWorldAttempt::requirements(world, 16384, 0);
            auto memory = std::make_shared<RetainedMemoryBudget>(needed.totalBytes);
            PhysicsWorkerBudget workers{memory, 1, 0};
            const auto speed = scenario.agent.maximumSpeed;
            const VelocityControlMap map{
                {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
            std::optional<Candidate> candidate;
            std::shared_ptr<NavigationReservations> table;
            const float time = float(setup.ticks) * scenario.timeStep;
            {
                PhysicsWorldAttempt attempt{world, workers, *memory, journey.work, 16384, 0, time};
                candidate = prepareGroundTerminal(attempt.preview(),
                                                  {reference.agent(),
                                                   *plan.constraint(),
                                                   plan.clearanceRadius(),
                                                   offset,
                                                   endpoint,
                                                   settings.tracking.arrivalTolerance,
                                                   {},
                                                   1},
                                                  Sequence{map, {}, {}, 8, 64, scenario.timeStep});
                require(candidate->certificate.accepted(),
                        "same terminal family fully certified against Service leaf");
                table = reserveReference(
                    attempt, *candidate, scenario, time, scale, late ? Outcome::complete : outcome);
            }
            Context f{journey,
                      session,
                      reference,
                      workers,
                      *memory,
                      *candidate,
                      map,
                      table,
                      setup.ticks,
                      endpoint,
                      source.velocity,
                      {},
                      scale,
                      late};
            const auto frames = consume(f, outcome, wrongInterval);
            std::cout << label << " scale=" << scale << " turn=" << turn
                      << " category=" << int(outcome) << " wrong_interval=" << wrongInterval
                      << " late=" << late << " frames=" << frames << " work=" << journey.work.used()
                      << '\n';
            return frames;
        });
}
inline std::size_t
exercise(float scale, bool turn, Outcome outcome, bool wrongInterval, bool late) {
    return withContext(scale, turn, outcome, wrongInterval, late, "service_terminal_case", execute);
}
inline void run() {
    std::cout << "service_terminal_contract_begin\n";
    std::size_t frames{};
    for (float scale : {.5F, 1.F, 2.F})
        for (bool turn : {false, true}) {
            frames += exercise(scale, turn, Outcome::complete, false, false);
            for (bool late : {false, true}) {
                for (auto outcome : {Outcome::reservationRefusal,
                                     Outcome::staleApplication,
                                     Outcome::unrepresentable})
                    frames += exercise(scale, turn, outcome, false, late);
                for (bool wrongInterval : {false, true})
                    frames += exercise(scale, turn, Outcome::sourceMismatch, wrongInterval, late);
            }
        }
    require(frames > std::size_t{6} * (8 + 64),
            "six complete sequences plus physically moving prefixes before explicit perturbations");
    std::cout
        << "service_terminal_contract cases=66 categories=5 sequences=6 complete_frames=432 frames="
        << frames << '\n';
}
} // namespace rgn::test_lab::test::service_terminal
