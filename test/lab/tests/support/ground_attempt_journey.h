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
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/world_attempt.h"
#include "driver_selection_observation.h"
#include "ground_continuation.h"
#include "ground_terminal_candidate.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
using namespace physics_detail;

// Explicit diagnostic journey, not a new SDK/Engine execution mode. The route
// comes from the existing Engine; its leaf, controller, driver and physical
// application retain their owners. No pose/velocity reset, inferred parking,
// support projection, retry, quota renewal or final arrival is synthesized.
struct AttemptJourney {
    const Scenario& scenario;
    const NavigationAgentSettings& settings;
    NavigationEngine& engine;
    NavigationEngineAgentHandle agent;
    PhysicsWorld& world;
    Vec3 offset;
    std::ostream& trace;
    PhysicsBranchWork work;
    std::size_t neutralPreviewSteps{};
    std::size_t terminalApproachSteps{};
    std::size_t elapsed{};
    Vec3 previousVelocity{};
    NavigationMotionControl control{};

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
    void refusalWitness(const MovementController& cursor,
                        const motion_detail::IMotionDriverRollout& rollout,
                        const NavigationDrivenState& observed) {
        const auto config = dynamics();
        const motion_detail::MotionDriverRolloutInput input{
            config.driver, config.environment, observed.motion.state, scenario.timeStep};
        double minimum = std::numeric_limits<double>::infinity();
        std::size_t evaluations{}, feasible{}, supported{};
        const auto evaluate = [&](const NavigationMotionControl& command) {
            const auto step = rollout.immediate(input, command, evaluations);
            const auto violation =
                motion_detail::drivenVelocityViolation(cursor.agent(),
                                                       observed.motion.state.linearVelocity,
                                                       observed.observedAcceleration,
                                                       step.state.linearVelocity,
                                                       scenario.timeStep);
            minimum = std::min(minimum, violation);
            if (violation != 0)
                return;
            ++feasible;
            const auto* plan = cursor.motionPlan();
            if (plan->constraint()->permitsSegment(observed.motion.state.transform.translation,
                                                   step.state.transform.translation,
                                                   plan->clearanceRadius()))
                ++supported;
        };
        evaluate(observed.control);
        const auto previousViolation = minimum;
        // Finite diagnostic grid only: a witness proves existence for this source;
        // no witness proves neither infeasibility nor universal solver completeness.
        // Never applied or substituted for the rejected production candidate.
        for (float x : {-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F})
            for (float y : {-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F})
                for (float z : {-1.F, -.5F, -.25F, -.125F, 0.F, .125F, .25F, .5F, 1.F}) {
                    NavigationMotionControl command;
                    command.throttle = x;
                    command.steering = y;
                    command.lift = z;
                    evaluate(command);
                }
        std::cout << "ground_attempt_witness samples=" << evaluations
                  << " previous_violation=" << previousViolation << " minimum_violation=" << minimum
                  << " feasible=" << feasible << " supported=" << supported << '\n';
    }
    bool travel(Vec3 goal, std::size_t leg) {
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
        for (std::size_t tick = 0; tick < scenario.maximumSteps; ++tick) {
            const auto source = world.state();
            const float time = static_cast<float>(elapsed) * scenario.timeStep;
            PhysicsWorldAttempt attempt{world, workers, *memory, work, 16384, 0, time};
            const PhysicsMotionDriverRollout rollout{attempt.preview(), map, offset};
            NavigationDrivenState observed;
            observed.motion.state = rollout.sourceState();
            observed.observedAcceleration =
                (source.velocity - previousVelocity) / scenario.timeStep;
            observed.control = control;
            const DriverSelectionObservation observedRollout{
                rollout, cursor.agent(), observed.observedAcceleration};
            motion_detail::ControllerStepTransaction admission{cursor};
            std::optional<NavigationDrivenStepOrigin> origin;
            const auto candidate = motion_detail::driveMovementStep(
                cursor, observedRollout, dynamics(), observed, scenario.timeStep, false, &origin);
            require(sameInputState(world.state(), source),
                    "candidate leaves the real source intact");
            const auto anchor = source.position - offset;
            trace << leg << ',' << tick << ',' << elapsed << ',' << anchor.x << ',' << anchor.y
                  << ',' << anchor.z << ',' << source.velocity.x << ',' << source.velocity.y << ','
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
                refusalWitness(cursor, rollout, observed);
                require(sameInputState(world.state(), source),
                        "diagnostic witnesses never apply a rejected command");
                return false;
            }
            require(origin == NavigationDrivenStepOrigin::model,
                    "no parking promise can bypass physical prediction");
            terminalReached = candidate.movement.reachedPathEnd;
            const auto application = attempt.apply(world,
                                                   map.request(candidate.next.control),
                                                   time,
                                                   scenario.timeStep,
                                                   PhysicsApplicationPermission::permitted);
            const auto* applied = std::get_if<PhysicsStepResult>(&application);
            require(applied && applied->succeeded(), "physical application acknowledged once");
            require(applied->observation.position - offset
                            == candidate.next.motion.state.transform.translation
                        && applied->observation.velocity
                               == candidate.next.motion.state.linearVelocity
                        && (applied->observation.velocity - source.velocity) / scenario.timeStep
                               == candidate.next.observedAcceleration,
                    "closed prediction and actual response/derivative remain exactly equal");
            previousVelocity = source.velocity;
            control = candidate.next.control;
            ++elapsed;
            admission.commit(); // Local cursor only, after the factual World receipt.
            const auto actual = applied->observation;
            if (candidate.movement.reachedPathEnd && actual.velocity == Vec3{}
                && candidate.next.observedAcceleration == Vec3{}
                && distance(actual.position - offset, resolvedGoal)
                       <= settings.tracking.arrivalTolerance) {
                std::cout << "ground_attempt_arrival leg=" << leg << " tick=" << tick << '\n';
                return true;
            }
        }
        std::cout << "ground_attempt_limit leg=" << leg << " ticks=" << scenario.maximumSteps
                  << " distance=" << distance(world.state().position - offset, goal) << '\n';
        const auto actual = world.state();
        const auto anchor = actual.position - offset;
        const auto requested = map.request(control);
        std::cout << "ground_attempt_limit_state active=" << actual.active
                  << " position=" << anchor.x << ',' << anchor.y << ',' << anchor.z
                  << " velocity=" << actual.velocity.x << ',' << actual.velocity.y << ','
                  << actual.velocity.z << " requested_velocity=" << requested.x << ','
                  << requested.y << ',' << requested.z << '\n';
        if (neutralPreviewSteps != 0)
            previewNeutral(cursor, goal, resolvedGoal, workers, *memory);
        if (terminalApproachSteps != 0)
            previewTerminal(cursor, map, resolvedGoal, workers, *memory, terminalReached);
        return false;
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
        const auto& plan = *cursor.motionPlan();
        const GroundTerminalInput input{cursor.agent(),
                                        *plan.constraint(),
                                        plan.clearanceRadius(),
                                        offset,
                                        goal,
                                        settings.tracking.arrivalTolerance,
                                        (before.velocity - previousVelocity) / scenario.timeStep,
                                        map,
                                        {},
                                        terminalApproachSteps,
                                        neutralPreviewSteps,
                                        scenario.timeStep,
                                        dynamics().driver.sweeps};
        const auto candidate = prepareGroundTerminal(attempt.preview(), input, control);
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
                  << " inactive=" << policy.inactive << " supported=" << policy.supported
                  << " maximum_violation=" << policy.maximumViolation
                  << " zero_velocity=" << (previous.velocity == Vec3{})
                  << " zero_acceleration=" << (certificate.finalAcceleration == Vec3{})
                  << " requested_distance=" << distance(previous.position - offset, requestedGoal)
                  << " resolved_distance=" << distance(previous.position - offset, resolvedGoal)
                  << " work=" << work.used() << '\n';
    }
};

inline int runAttemptJourney(int argc, char** argv) {
    require((argc >= 6 && argc <= 8) && std::string(argv[1]) == "--ground-attempt",
            "usage: --ground-attempt output-directory smoothing-id case-index barrier "
            "[neutral-preview-steps [terminal-approach-steps]]");
    const auto identity = [](const char* argument) {
        std::size_t consumed{};
        const std::string text{argument};
        const auto value = std::stoul(text, &consumed);
        require(consumed == text.size(), "complete numeric fixture identity required");
        return value;
    };
    const auto mode = identity(argv[3]);
    const auto index = identity(argv[4]);
    const auto barrier = identity(argv[5]);
    const auto neutralSteps = argc >= 7 ? identity(argv[6]) : 0UL;
    const auto approachSteps = argc == 8 ? identity(argv[7]) : 0UL;
    require(mode <= static_cast<unsigned long>(SmoothingMode::gradientDescentNaturalSpline)
                && index < 12 && barrier <= 1,
            "explicit Ground fixture identities");
    const float scales[]{.5F, 1.F, 2.F};
    const float scale = scales[index / 4];
    const bool turn = (index % 4) / 2 != 0;
    const bool reverse = index % 2 != 0;
    std::filesystem::create_directories(argv[2]);
    std::ofstream trace(std::filesystem::path(argv[2]) / "journey.csv");
    require(bool(trace), "explicit journey trace owner");
    trace << std::setprecision(std::numeric_limits<float>::max_digits10);
    trace << "leg,tick,elapsed,px,py,pz,vx,vy,vz,status,valid,reached,work,contacts,distance\n";
    const bool complete =
        withFixture(scale,
                    turn,
                    reverse,
                    barrier != 0,
                    static_cast<SmoothingMode>(mode),
                    [&](const Scenario& scenario,
                        const NavigationAgentSettings& settings,
                        NavigationEngine& engine,
                        NavigationEngineAgentHandle agent,
                        PhysicsWorld& world,
                        Vec3 offset) {
                        // One cumulative episode ledger across both legs and all captures.
                        // The explicit episode ceiling quotes 20,000 operations per step slot
                        // across both 2,048-step legs. It is not a fresh per-attempt grant:
                        // teardown releases bytes, never work credits.
                        AttemptJourney journey{scenario,
                                               settings,
                                               engine,
                                               agent,
                                               world,
                                               offset,
                                               trace,
                                               PhysicsBranchWork{2 * scenario.maximumSteps * 20000},
                                               neutralSteps,
                                               approachSteps};
                        require(neutralSteps <= scenario.maximumSteps,
                                "neutral preview stays within fixture horizon");
                        require(approachSteps == 0
                                    || (neutralSteps != 0
                                        && approachSteps <= scenario.maximumSteps - neutralSteps),
                                "explicit terminal sequence stays within fixture horizon");
                        const bool outward = journey.travel(scenario.agent.goal, 0);
                        const bool returning = outward && journey.travel(scenario.agent.start, 1);
                        std::cout << "ground_attempt_result case=" << index << " smoothing=" << mode
                                  << " barrier=" << barrier << " outward=" << outward
                                  << " returning=" << returning << " updates=" << journey.elapsed
                                  << " work=" << journey.work.used() << " declared_bytes="
                                  << PhysicsWorldAttempt::requirements(world, 16384, 0).totalBytes
                                  << '\n';
                        return returning;
                    });
    trace.flush();
    require(bool(trace), "journey trace write completed");
    return complete ? 0 : 1; // Incomplete/refused journeys cannot report a pass.
}
} // namespace rgn::test_lab::test::ground
