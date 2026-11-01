#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <tuple>
#include <variant>

#include "../../src/physics/command_sequence_choice.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/driven_prediction.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "driver_selection_observation.h"
#include "ground_continuation.h"
#include "ground_journey_observation.h"
#include "ground_step_admission.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_linear_sequence.h"
#include "ground_terminal_preparation.h"
#include "ground_terminal_sequence.h"
#include "ground_tracking_continuation.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
using namespace physics_detail;

// Explicit diagnostic journey, not a new SDK/Engine execution mode. The route
// comes from the existing Engine; its leaf, controller, driver and physical
// application retain their owners. No pose/velocity reset, inferred parking,
// support projection, retry, quota renewal or final arrival is synthesized.
struct AttemptJourney {
    // Fixture composition selects the family; preparation/execution use contracts.
    using TerminalSequence = PhysicsSequenceChoice<PhysicsVelocitySequence,
                                                   LinearVelocitySequence,
                                                   ClampedVelocitySequence>;
    using TrackingContinuation = GroundTrackingContinuation<GroundClampedStoppingFamily>;
    const Scenario& scenario;
    const NavigationAgentSettings& settings;
    NavigationEngine& engine;
    NavigationEngineAgentHandle agent;
    PhysicsWorld& world;
    Vec3 offset;
    std::ostream& trace;
    PhysicsBranchWork work;
    // Exact diagnostic forecast; maximum resting forecast for terminal execution.
    // Completion requires actual ordered arrival at rest, not a minimum hold time.
    std::size_t neutralPreviewSteps{};
    std::size_t terminalApproachSteps{};
    bool executeTerminal{};
    std::size_t elapsed{};
    Vec3 previousVelocity{};
    NavigationMotionControl control{};
    // Retain the original terminal refusal facts, never an execution grant.
    std::optional<GroundTerminalStepResult> terminalFailure{std::nullopt};

    bool observeProgress{};
    std::size_t predictionRequests{}, predictionSteps{}, anticipations{};
    // Optional extra coordination check, never a physics permission. Composition
    // owns this synchronous borrowed gate through the whole journey; captures,
    // sequences and acknowledgements retain no pointer to it after their call.
    const IGroundStepAdmission* stepAdmission{nullptr};

    NavigationDrivenSettings dynamics() const {
        NavigationDrivenSettings result;
        result.parkingEnabled = false; // This host supplies no instantaneous hold.
        result.environment.gravity = scenario.gravity;
        result.driver.predictionSteps = 1;
        result.driver.horizon = scenario.timeStep;
        result.driver.sweeps = 1;
        result.driver.orientationWeight = 0;
        result.driver.angularVelocityWeight = 0;
        return result;
    }
    MovementController controller(Vec3 goal) {
        require(bool(engine.navigate(agent, world.state().position - offset, goal)),
                "Ground route admitted from the current physical anchor");
        NavigationAgentProfile profile;
        profile.radius = settings.body.radius;
        profile.height = settings.body.height;
        profile.maximumSpeed = settings.motion.maximumSpeed;
        profile.maximumAcceleration = settings.motion.maximumAcceleration;
        profile.maximumDeceleration = settings.motion.maximumDeceleration;
        profile.maximumJerk = settings.motion.maximumJerk;
        MovementController result{profile, settings.tracking};
        const auto plan = engine.motionPlan(agent);
        require(plan && plan->segmentCount() == 1 && plan->segment(0)
                    && result.setMotionPlan(*plan->segment(0)),
                "single owned Ground leaf installed without a replacement route");
        const auto& points = result.motionPlan()->path().points;
        if (!points.empty()) {
            const auto endpoint = points.back().position;
            std::cout << "ground_attempt_destination requested=" << goal.x << ',' << goal.y << ','
                      << goal.z << " leaf_endpoint=" << endpoint.x << ',' << endpoint.y << ','
                      << endpoint.z << " projection_distance=" << distance(endpoint, goal) << '\n';
        }
        return result;
    }
    motion_detail::DrivenStepPreparation prepareTracking(MovementController& cursor,
                                                         PhysicsWorldAttempt& attempt,
                                                         const VelocityControlMap& map,
                                                         const PhysicsState& source,
                                                         Vec3 goal,
                                                         std::size_t leg,
                                                         std::size_t tick) {
        const PhysicsMotionDriverRollout rollout{attempt.preview(), map, offset};
        NavigationDrivenState observed;
        observed.motion.state = rollout.sourceState();
        observed.observedAcceleration = (source.velocity - previousVelocity) / scenario.timeStep;
        observed.control = control;
        const DriverSelectionObservation observedRollout{
            rollout, cursor.agent(), observed.observedAcceleration};
        std::optional<NavigationDrivenStepOrigin> origin;
        const TerminalIntentSelection selection;
        const auto computed =
            preparePhysicalDrivenMovement(cursor,
                                          attempt.preview(),
                                          {observedRollout,
                                           dynamics(),
                                           observed,
                                           map,
                                           offset,
                                           scenario.timeStep,
                                           executeTerminal ? &selection : nullptr},
                                          &origin);
        predictionRequests += computed.requested ? 1U : 0U;
        predictionSteps += computed.previewSteps;
        anticipations += computed.anticipated ? 1U : 0U;
        const auto& preparation = computed.step;
        require(sameInputState(world.state(), source), "candidate leaves the real source intact");
        if (preparation.deferredIntent) {
            require(!origin && !observedRollout.witness(),
                    "terminal selection precedes ordinary body preparation");
            return preparation;
        }
        const auto& candidate = preparation.movement;
        const auto anchor = source.position - offset;
        trace << leg << ',' << tick << ',' << elapsed << ',' << anchor.x << ',' << anchor.y << ','
              << anchor.z << ',' << source.velocity.x << ',' << source.velocity.y << ','
              << source.velocity.z << ',' << static_cast<int>(candidate.status) << ','
              << candidate.movement.valid << ',' << candidate.movement.reachedPathEnd << ','
              << work.used() << ',' << source.terrainContacts << ',' << distance(anchor, goal)
              << '\n';
        if (!candidate.movement.valid) {
            observedRollout.report();
            std::cout << "ground_attempt_refusal leg=" << leg << " tick=" << tick
                      << " status=" << static_cast<int>(candidate.status)
                      << " contains=" << cursor.motionPlan()->constraint()->contains(anchor)
                      << " stationary="
                      << cursor.motionPlan()->constraint()->permitsSegment(
                             anchor, anchor, cursor.motionPlan()->clearanceRadius())
                      << '\n';
            reportDriverRefusal(cursor, rollout, observed, dynamics(), scenario.timeStep);
            require(sameInputState(world.state(), source),
                    "diagnostic witnesses never apply a rejected command");
        } else {
            require(origin == NavigationDrivenStepOrigin::model,
                    "no parking promise can bypass physical prediction");
        }
        return preparation;
    }
    GroundTrackingApplication applyTracking(PhysicsWorldAttempt& attempt,
                                            const VelocityControlMap& map,
                                            const NavigationDrivenMovement& candidate,
                                            const PhysicsState& source,
                                            float time,
                                            Vec3 goal) {
        if (!admitGroundStep(stepAdmission,
                             {source,
                              candidate.next.motion.state.transform.translation + offset,
                              time,
                              scenario.timeStep,
                              GroundStepKind::tracking}))
            return GroundTrackingApplication::refused;
        const auto application = attempt.apply(world,
                                               map.request(candidate.next.control),
                                               time,
                                               scenario.timeStep,
                                               PhysicsApplicationPermission::permitted);
        if (!std::holds_alternative<PhysicsStepResult>(application))
            throw std::runtime_error("physical application acknowledged once");
        const auto& applied = std::get<PhysicsStepResult>(application);
        require(applied.succeeded(), "physical application acknowledged once");
        require(applied.observation.position - offset
                        == candidate.next.motion.state.transform.translation
                    && applied.observation.velocity == candidate.next.motion.state.linearVelocity
                    && (applied.observation.velocity - source.velocity) / scenario.timeStep
                           == candidate.next.observedAcceleration,
                "closed prediction and actual response/derivative remain exactly equal");
        previousVelocity = source.velocity;
        control = candidate.next.control;
        ++elapsed;
        const bool arrived = candidate.movement.reachedPathEnd
                             && applied.observation.velocity == Vec3{}
                             && candidate.next.observedAcceleration == Vec3{}
                             && distance(applied.observation.position - offset, goal)
                                    <= settings.tracking.arrivalTolerance;
        return arrived ? GroundTrackingApplication::arrived : GroundTrackingApplication::continued;
    }
    GroundTerminalCandidate<TerminalSequence> terminalCandidate(const MovementController& cursor,
                                                                PhysicsWorldAttempt& attempt,
                                                                const VelocityControlMap& map,
                                                                Vec3 goal,
                                                                Vec3 acceleration,
                                                                std::size_t restingSteps) const {
        const auto& plan = *cursor.motionPlan();
        const auto source = attempt.preview().linearSource();
        if (!source)
            throw PhysicsRolloutError{PhysicsBranchFailure::unsupportedSource, std::nullopt};
        const PhysicsVelocitySequence prototype{
            map, control, {}, terminalApproachSteps, restingSteps, scenario.timeStep};
        return prepareFirstCertifiedGroundTerminal(
            attempt.preview(),
            {cursor.agent(),
             *plan.constraint(),
             plan.clearanceRadius(),
             offset,
             goal,
             settings.tracking.arrivalTolerance,
             acceleration,
             dynamics().driver.sweeps},
            std::tuple{
                prototype,
                LinearVelocitySequence{prototype},
                ClampedVelocitySequence{prototype, source->observation.velocity, acceleration}},
            GroundTerminalFamilyReporter{std::cout});
    }
    std::optional<bool> terminalStep(MovementController& cursor,
                                     PhysicsWorldAttempt& attempt,
                                     GroundTerminalExecution<TerminalSequence>& execution,
                                     Vec3 goal,
                                     Vec3 acceleration,
                                     std::size_t leg,
                                     std::size_t tick) {
        const auto& plan = *cursor.motionPlan();
        const auto result = execution.step(attempt,
                                           world,
                                           {cursor.agent(),
                                            *plan.constraint(),
                                            plan.clearanceRadius(),
                                            offset,
                                            goal,
                                            settings.tracking.arrivalTolerance},
                                           acceleration,
                                           PhysicsApplicationPermission::permitted,
                                           stepAdmission);
        const auto* actual = result.physics();
        if (actual && actual->completed()) {
            previousVelocity = result.sourceVelocity;
            ++elapsed; // Actual elapsed interval, also when a completed receipt fails.
            const auto anchor = actual->observation.position - offset;
            const auto velocity = actual->observation.velocity;
            const auto precision = std::cout.precision();
            std::cout << std::setprecision(std::numeric_limits<float>::max_digits10)
                      << "ground_journey_terminal_application leg=" << leg << " tick=" << tick
                      << " elapsed=" << elapsed << " x=" << anchor.x << " y=" << anchor.y
                      << " z=" << anchor.z << " vx=" << velocity.x << " vy=" << velocity.y
                      << " vz=" << velocity.z << " work=" << work.used() << '\n';
            std::cout.precision(precision);
        }
        if (!result.succeeded()) {
            terminalFailure = result;
            std::cout << "ground_journey_terminal_refusal leg=" << leg << " tick=" << tick
                      << " status=" << int(result.status)
                      << " certificate=" << int(result.certificate.failure)
                      << " replay=" << int(result.certificate.replay.failure) << '\n';
            return false;
        }
        if (execution.phase() != GroundTerminalPhase::completed)
            return std::nullopt;
        const auto state = world.state();
        const auto derivative = (state.velocity - previousVelocity) / scenario.timeStep;
        const auto observed =
            cursor.update({state.position - offset, state.velocity, derivative}, scenario.timeStep);
        require(observed.valid && observed.reachedPathEnd && state.velocity == Vec3{}
                    && derivative == Vec3{}
                    && distance(state.position - offset, goal)
                           <= settings.tracking.arrivalTolerance,
                "terminal physical completion also satisfies the original ordered route");
        control = {}; // Explicit fixture resting request is the linear map's zero control.
        std::cout << "ground_attempt_arrival leg=" << leg << " tick=" << tick << " terminal=1\n";
        return true;
    }
    bool observedArrival(MovementController& cursor,
                         const PhysicsState& source,
                         Vec3 goal,
                         std::size_t leg,
                         std::size_t tick) {
        // Observation-only completion in this fixed, serialized World: two actual
        // zero velocities and solver-owned sleep are already known. No new body
        // command/capture/permission or speculative hold is needed. The immutable
        // leaf still checks its ordered endpoint; rollback tracking on refusal.
        // This is not a stop operation or a future-perturbation guarantee.
        // Own predicates/checkpoint: O(1) time/stack, no allocation; existing
        // controller/oracle traversal, callbacks, allocations and reclamation
        // retain their costs. Twelve observed-rest regressions spend zero physics
        // operations; no CPU gain or general constant-time navigation claimed.
        if (!executeTerminal || elapsed == 0 || source.active || source.velocity != Vec3{}
            || previousVelocity != Vec3{}
            || distance(source.position - offset, goal) > settings.tracking.arrivalTolerance)
            return false;
        motion_detail::ControllerStepTransaction checkpoint{cursor};
        const auto observed = cursor.update({source.position - offset, {}, {}}, scenario.timeStep);
        if (!observed.valid || !observed.reachedPathEnd)
            return false;
        if (!sameInputState(source, world.state()))
            throw PhysicsRolloutError{PhysicsBranchFailure::staleObservation, std::nullopt};
        checkpoint.commit();
        control = {};
        const auto anchor = source.position - offset;
        const auto precision = std::cout.precision();
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10)
                  << "ground_journey_observed_arrival leg=" << leg << " tick=" << tick
                  << " elapsed=" << elapsed << " x=" << anchor.x << " y=" << anchor.y
                  << " z=" << anchor.z << " vx=" << source.velocity.x << " vy=" << source.velocity.y
                  << " vz=" << source.velocity.z << " work=" << work.used() << '\n';
        std::cout.precision(precision);
        std::cout << "ground_attempt_arrival leg=" << leg << " tick=" << tick << " observed=1\n";
        return true;
    }
    GroundArrivalStage
    prepareArrival(MovementController& cursor,
                   PhysicsWorldAttempt& attempt,
                   const VelocityControlMap& map,
                   TrackingContinuation& continuation,
                   std::optional<GroundTerminalExecution<TerminalSequence>>& execution,
                   const PhysicsState& source,
                   Vec3 goal,
                   std::size_t leg,
                   std::size_t tick) {
        // Actual observation at the strategy boundary, not a fitted or
        // predicted body. Keep the frame even though no ordinary fit ran.
        const auto anchor = source.position - offset;
        const auto precision = std::cout.precision();
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10)
                  << "ground_journey_terminal_source leg=" << leg << " tick=" << tick
                  << " elapsed=" << elapsed << " x=" << anchor.x << " y=" << anchor.y
                  << " z=" << anchor.z << " vx=" << source.velocity.x << " vy=" << source.velocity.y
                  << " vz=" << source.velocity.z << '\n';
        std::cout.precision(precision);
        const auto remaining = scenario.maximumSteps - tick;
        if (remaining <= terminalApproachSteps) {
            terminalFailure.emplace();
            terminalFailure->status = GroundTerminalStepStatus::horizonRejected;
            std::cout << "ground_journey_terminal_horizon leg=" << leg << " tick=" << tick
                      << " remaining=" << remaining << '\n';
            return GroundArrivalStage::refused;
        }
        // Keep the configured approach and cap only its resting forecast
        // by the actual leg deadline. This is NOT a shortened certificate:
        // prepare/revalidate the whole selected sequence with the SAME
        // final rest, derivatives, support and goal predicates. No retry,
        // borrowed leg quota, new duration default or speculative stop.
        // O(1) own time/space; search/replay/callback costs retain their
        // contracts. A shorter forecast can still be refused physically.
        const auto restingSteps = std::min(neutralPreviewSteps, remaining - terminalApproachSteps);
        const auto preparation =
            continuation.prepareArrival(*this,
                                        cursor,
                                        attempt,
                                        map,
                                        goal,
                                        (source.velocity - previousVelocity) / scenario.timeStep,
                                        restingSteps);
        const auto* prepared = std::get_if<GroundTerminalCandidate<TerminalSequence>>(&preparation);
        if (!prepared || !prepared->certificate.accepted()) {
            terminalFailure.emplace();
            terminalFailure->status = GroundTerminalStepStatus::certificateRejected;
            if (prepared)
                terminalFailure->certificate = prepared->certificate;
            else {
                terminalFailure->certificate.failure = PhysicsContinuationFailure::replay;
                terminalFailure->certificate.replay.failure =
                    std::get<PhysicsBranchFailure>(preparation);
            }
            if (!continuation.advance(*this, cursor, attempt, source, remaining, leg, tick))
                return GroundArrivalStage::refused;
            return GroundArrivalStage::continued;
        }
        const auto& terminal = *prepared;
        execution.emplace(terminal, remaining);
        std::cout << "ground_journey_terminal_prepared leg=" << leg << " tick=" << tick
                  << " accepted=" << terminal.certificate.accepted()
                  << " samples=" << terminal.evaluations << " steps=" << terminal.sequence.size()
                  << " remaining=" << remaining << " work=" << work.used() << '\n';
        return GroundArrivalStage::prepared;
    }
    bool travel(Vec3 goal, std::size_t leg) {
        terminalFailure.reset();
        auto cursor = controller(goal);
        const auto& points = cursor.motionPlan()->path().points;
        require(!points.empty(), "resolved endpoint belongs to the admitted leaf");
        const auto resolvedGoal = points.back().position;
        const auto resources = PhysicsWorldAttempt::requirements(world, 16384, 0);
        auto memory = std::make_shared<RetainedMemoryBudget>(resources.totalBytes);
        PhysicsWorkerBudget workers{memory, 1, 0};
        const auto speed = scenario.agent.maximumSpeed;
        const VelocityControlMap map{
            {{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
        bool terminalReached{};
        std::optional<GroundTerminalExecution<TerminalSequence>> execution;
        TrackingContinuation continuation{GroundClampedStoppingFamily{}};
        for (std::size_t tick = 0; tick < scenario.maximumSteps; ++tick) {
            const auto source = world.state();
            if (observedArrival(cursor, source, resolvedGoal, leg, tick))
                return true;
            const float time = static_cast<float>(elapsed) * scenario.timeStep;
            PhysicsWorldAttempt attempt{world, workers, *memory, work, 16384, 0, time};
            motion_detail::ControllerStepTransaction admission{cursor};
            if (!execution) {
                const auto tracked = continuation.step(*this,
                                                       cursor,
                                                       attempt,
                                                       map,
                                                       source,
                                                       goal,
                                                       resolvedGoal,
                                                       time,
                                                       leg,
                                                       tick,
                                                       scenario.maximumSteps - tick);
                if (tracked.status == GroundTrackingAdvance::refused)
                    return false;
                if (tracked.status != GroundTrackingAdvance::deferred) {
                    terminalReached = tracked.reached;
                    admission.commit();
                    if (tracked.status == GroundTrackingAdvance::arrived) {
                        std::cout << "ground_attempt_arrival leg=" << leg << " tick=" << tick
                                  << '\n';
                        return true;
                    }
                    continue;
                }
                terminalReached = true;
                const auto arrival = prepareArrival(
                    cursor, attempt, map, continuation, execution, source, resolvedGoal, leg, tick);
                switch (arrival) {
                    case GroundArrivalStage::refused:
                        return false;
                    case GroundArrivalStage::continued:
                        admission.commit();
                        continue;
                    case GroundArrivalStage::prepared:
                        break;
                }
            }
            const auto ended =
                terminalStep(cursor,
                             attempt,
                             *execution,
                             resolvedGoal,
                             (source.velocity - previousVelocity) / scenario.timeStep,
                             leg,
                             tick);
            if (!ended || *ended)
                admission.commit();
            if (ended)
                return *ended;
        }
        reportLimit(cursor, map, goal, resolvedGoal, workers, *memory, terminalReached, leg);
        return false;
    }
    // Diagnostics retain the failed journey and spend the same work ledger;
    // they never apply their forecast or renew a movement permission.
    void reportLimit(MovementController& cursor,
                     const VelocityControlMap& map,
                     Vec3 goal,
                     Vec3 resolvedGoal,
                     const IPhysicsWorkerAdmission& workers,
                     const RetainedMemoryBudget& memory,
                     bool terminalReached,
                     std::size_t leg) {
        std::cout << "ground_attempt_limit leg=" << leg << " ticks=" << scenario.maximumSteps
                  << " distance=" << distance(world.state().position - offset, goal) << '\n';
        const auto actual = world.state();
        const auto anchor = actual.position - offset;
        const auto requested = map.request(control);
        if (observeProgress) {
            constexpr float grid[]{-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F};
            const GroundJourneyObservation observation{{cursor,
                                                        world,
                                                        workers,
                                                        memory,
                                                        work,
                                                        map,
                                                        dynamics(),
                                                        offset,
                                                        previousVelocity,
                                                        control,
                                                        scenario.timeStep,
                                                        float(elapsed) * scenario.timeStep,
                                                        leg,
                                                        16384,
                                                        grid}};
            static_cast<void>(observation.report(std::cout));
        }
        std::cout << "ground_attempt_limit_state active=" << actual.active
                  << " position=" << anchor.x << ',' << anchor.y << ',' << anchor.z
                  << " velocity=" << actual.velocity.x << ',' << actual.velocity.y << ','
                  << actual.velocity.z << " requested_velocity=" << requested.x << ','
                  << requested.y << ',' << requested.z << '\n';
        if (neutralPreviewSteps != 0)
            previewNeutral(cursor, goal, resolvedGoal, workers, memory);
        if (terminalApproachSteps != 0)
            previewTerminal(cursor, map, resolvedGoal, workers, memory, terminalReached);
    }
    void previewTerminal(const MovementController& cursor,
                         const VelocityControlMap& map,
                         Vec3 goal,
                         const IPhysicsWorkerAdmission& workers,
                         const RetainedMemoryBudget& memory,
                         bool orderedTerminal) {
        if (!orderedTerminal) {
            std::cout << "ground_terminal_candidate eligible=0\n";
            return;
        }
        const auto before = world.state();
        const float time = float(elapsed) * scenario.timeStep;
        PhysicsWorldAttempt attempt{world, workers, memory, work, 16384, 0, time};
        const auto candidate =
            terminalCandidate(cursor,
                              attempt,
                              map,
                              goal,
                              (before.velocity - previousVelocity) / scenario.timeStep,
                              neutralPreviewSteps);
        require(candidate.certificate.last && sameInputState(before, world.state())
                    && attempt.validateSource(world, time) == PhysicsBranchFailure::none,
                "terminal candidate remains a closed-source forecast, never a live application");
        std::cout << "ground_terminal_candidate eligible=1 accepted="
                  << candidate.certificate.accepted()
                  << " failure=" << int(candidate.certificate.failure)
                  << " samples=" << candidate.evaluations << " steps=" << candidate.sequence.size()
                  << " distance="
                  << distance(candidate.certificate.last->observation.position - offset, goal)
                  << " work=" << work.used() << '\n';
    }
    void previewNeutral(const MovementController& cursor,
                        Vec3 requestedGoal,
                        Vec3 resolvedGoal,
                        const IPhysicsWorkerAdmission& workers,
                        const RetainedMemoryBudget& memory) {
        const auto before = world.state();
        const float time = static_cast<float>(elapsed) * scenario.timeStep;
        PhysicsWorldAttempt attempt{world, workers, memory, work, 16384, 0, time};
        const auto& plan = *cursor.motionPlan();
        GroundContinuationPolicy policy{cursor.agent(),
                                        *plan.constraint(),
                                        plan.clearanceRadius(),
                                        offset,
                                        resolvedGoal,
                                        settings.tracking.arrivalTolerance};
        const auto certificate = certifyPhysicsContinuation(
            attempt.preview(),
            before,
            (before.velocity - previousVelocity) / scenario.timeStep,
            neutralPreviewSteps,
            scenario.timeStep,
            [](std::size_t) { return Vec3{}; },
            policy);
        require(certificate.replay.succeeded && certificate.last
                    && sameInputState(before, world.state())
                    && attempt.validateSource(world, time) == PhysicsBranchFailure::none,
                "neutral preview preserves live source and cumulative credits");
        const auto& previous = certificate.last->observation;
        std::cout << "ground_neutral_preview steps=" << neutralPreviewSteps
                  << " inactive=" << policy.steps.inactive
                  << " supported=" << policy.steps.supported
                  << " maximum_violation=" << policy.steps.maximumViolation
                  << " zero_velocity=" << (previous.velocity == Vec3{})
                  << " zero_acceleration=" << (certificate.finalAcceleration == Vec3{})
                  << " requested_distance=" << distance(previous.position - offset, requestedGoal)
                  << " resolved_distance=" << distance(previous.position - offset, resolvedGoal)
                  << " work=" << work.used() << '\n';
    }
};

} // namespace rgn::test_lab::test::ground
