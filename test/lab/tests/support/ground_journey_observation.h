#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>

#include <cstddef>
#include <ios>
#include <limits>
#include <ostream>
#include <span>
#include <utility>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_terminal_preparation.h"
#include "ground_world_fixture.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
// Same synchronous family facts as preparation; report only, never an admission
// or a retained source. The composing caller owns the stream through delivery.
// Preserve stream/error behavior and observer ordering; no branch/World access.
struct GroundTerminalFamilyReporter {
    std::ostream& output;
    void operator()(const GroundTerminalFamilyAssessment& event) const {
        output << "ground_journey_terminal_family index=" << event.familyIndex
               << " accepted=" << event.certificate.accepted()
               << " cause=" << static_cast<int>(event.certificate.failure)
               << " samples=" << event.evaluations
               << " total_samples=" << event.cumulativeEvaluations << '\n';
    }
};

// Explicit private diagnostic, never a recovery/stop/actuation permission.
// All resources and settings are supplied by the serialized fixture owner.
// No mutation/reentry of World, route or stream during this synchronous call.
// The stream is caller-owned; exceptions and original resource failures escape.
struct GroundJourneyObservationInput {
    MovementController& controller;
    PhysicsWorld& world;
    const IPhysicsWorkerAdmission& workers;
    const RetainedMemoryBudget& memory;
    physics_detail::PhysicsBranchWork& work;
    physics_detail::VelocityControlMap map;
    NavigationDrivenSettings dynamics;
    Vec3 offset;
    Vec3 previousVelocity;
    NavigationMotionControl control;
    float interval;
    float time;
    std::size_t leg;
    std::size_t snapshotBytes;
    std::span<const float> grid;
};
struct GroundJourneyGridWitness {
    NavigationDrivenMovement prepared;
    double preparedCost{};
    std::size_t modelSteps{}, feasible{}, permitted{};
    double heldCost{};
    double bestCost{std::numeric_limits<double>::infinity()};
    Vec3 bestVelocity{};
};

// Borrowed read-only observation protocol, not another navigation engine. Native
// tracking is previewed under its existing value checkpoint; isolated physical
// samples use the same cumulative attempt ledger and never call apply/World::step.
// A finite witness proves only existence of a sampled admissible response; no
// witness proves neither infeasibility nor completeness of the driver or route.
// Counterfactual coordinates below query geometry only, never move the body.
// For N route points/G grid values: O(N+G^3) own orchestration, O(1) own storage.
// Native following/geometry queries, capture/restart/solver integration, stream
// callbacks, allocations and reclamation retain their costs; no speedup claimed.
class GroundJourneyObservation final {
public:
    explicit GroundJourneyObservation(GroundJourneyObservationInput input)
        : input_(std::move(input)) {}
    [[nodiscard]] GroundJourneyGridWitness report(std::ostream& output) const {
        const auto source = input_.world.state();
        const auto anchor = source.position - input_.offset;
        const auto progress = input_.controller.progress();
        const auto intent = [&] {
            motion_detail::ControllerStepTransaction checkpoint{input_.controller};
            return motion_detail::ControllerIntentAccess::follow(
                input_.controller,
                {anchor,
                 source.velocity,
                 (source.velocity - input_.previousVelocity) / input_.interval},
                input_.interval,
                false);
        }();
        output << "ground_limit_intent leg=" << input_.leg << " valid=" << intent.valid
               << " target=" << intent.target.x << ',' << intent.target.y << ',' << intent.target.z
               << " desired=" << intent.desiredVelocity.x << ',' << intent.desiredVelocity.y << ','
               << intent.desiredVelocity.z << " remaining=" << intent.remainingDistance
               << " index=" << intent.pathPointIndex << " reached=" << intent.reachedPathEnd
               << " progress_status=" << int(progress.status)
               << " stalled_seconds=" << progress.secondsWithoutProgress << '\n';
        requireOutput(output);
        reportRoute(output, anchor, intent);
        requireOutput(output);
        const auto result = gridWitness(source, intent);
        output << "ground_limit_prepared leg=" << input_.leg
               << " valid=" << result.prepared.movement.valid
               << " status=" << int(result.prepared.status)
               << " model_steps=" << result.prepared.modelSteps << " cost=" << result.preparedCost
               << " velocity=" << result.prepared.next.motion.state.linearVelocity.x << ','
               << result.prepared.next.motion.state.linearVelocity.y << ','
               << result.prepared.next.motion.state.linearVelocity.z << '\n';
        output << "ground_limit_grid leg=" << input_.leg << " model_steps=" << result.modelSteps
               << " feasible=" << result.feasible << " permitted=" << result.permitted
               << " held_cost=" << result.heldCost << " best_cost=" << result.bestCost
               << " best_velocity=" << result.bestVelocity.x << ',' << result.bestVelocity.y << ','
               << result.bestVelocity.z << '\n';
        requireOutput(output);
        require(sameInputState(source, input_.world.state()),
                "diagnostic preserves actual World state");
        const auto after = input_.controller.progress();
        require(after.status == progress.status
                    && after.secondsWithoutProgress == progress.secondsWithoutProgress
                    && after.referenceRemainingDistance == progress.referenceRemainingDistance
                    && after.pathPointIndex == progress.pathPointIndex,
                "diagnostic preparations preserve the original progress observation");
        return result;
    }

private:
    static void requireOutput(const std::ostream& output) {
        if (!output)
            throw std::ios_base::failure("Ground diagnostic output failed");
    }
    void reportRoute(std::ostream& output, Vec3 anchor, const MovementCommand& intent) const {
        const auto& points = input_.controller.path().points;
        const auto* plan = input_.controller.motionPlan();
        require(plan && plan->constraint(), "diagnostic needs the original supported leaf");
        const auto& support = *plan->constraint();
        const auto radius = plan->clearanceRadius();
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto p = points[i].position;
            output << "ground_limit_route leg=" << input_.leg << " index=" << i
                   << " position=" << p.x << ',' << p.y << ',' << p.z
                   << " visible=" << support.permitsSegment(anchor, p, radius) << " edge="
                   << (i == 0 || support.permitsSegment(points[i - 1].position, p, radius)) << '\n';
        }
        if (intent.pathPointIndex < points.size() && points.size() - intent.pathPointIndex > 1) {
            const auto corner = points[intent.pathPointIndex].position;
            const auto next = points[intent.pathPointIndex + 1].position;
            output << "ground_limit_counterfactual leg=" << input_.leg << " radius=" << radius
                   << " same_xy="
                   << support.permitsSegment({anchor.x, anchor.y, corner.z}, next, radius)
                   << " same_z="
                   << support.permitsSegment({corner.x, corner.y, anchor.z}, next, radius) << '\n';
        }
    }
    [[nodiscard]] GroundJourneyGridWitness gridWitness(const PhysicsState& source,
                                                       const MovementCommand& intent) const {
        using namespace physics_detail;
        PhysicsWorldAttempt attempt{input_.world,
                                    input_.workers,
                                    input_.memory,
                                    input_.work,
                                    input_.snapshotBytes,
                                    0,
                                    input_.time};
        const PhysicsMotionDriverRollout rollout{attempt.preview(), input_.map, input_.offset};
        NavigationDrivenState observed;
        observed.motion.state = rollout.sourceState();
        observed.observedAcceleration =
            (source.velocity - input_.previousVelocity) / input_.interval;
        observed.control = input_.control;
        const auto reference = motion_detail::shapeVelocityIntent(
            input_.controller.agent(),
            observed.movementState(),
            intent.desiredVelocity,
            input_.interval,
            0,
            true,
            intent.reachedPathEnd || input_.controller.isBraking());
        const motion_detail::MotionDriverRolloutInput rolloutInput{input_.dynamics.driver,
                                                                   input_.dynamics.environment,
                                                                   observed.motion.state,
                                                                   input_.interval};
        const auto* plan = input_.controller.motionPlan();
        GroundJourneyGridWitness result;
        {
            motion_detail::ControllerStepTransaction checkpoint{input_.controller};
            result.prepared = motion_detail::driveMovementStep(input_.controller,
                                                               rollout,
                                                               input_.dynamics,
                                                               observed,
                                                               input_.interval,
                                                               false,
                                                               nullptr);
        }
        const auto preparedError =
            result.prepared.next.motion.state.linearVelocity - reference.desiredVelocity;
        result.preparedCost = double(preparedError.x) * double(preparedError.x)
                              + double(preparedError.y) * double(preparedError.y)
                              + double(preparedError.z) * double(preparedError.z);
        const auto evaluate = [&](NavigationMotionControl command) {
            const auto predicted = rollout.immediate(rolloutInput, command, result.modelSteps);
            const auto velocity = predicted.state.linearVelocity;
            const auto error = velocity - reference.desiredVelocity;
            const double cost = double(error.x) * double(error.x)
                                + double(error.y) * double(error.y)
                                + double(error.z) * double(error.z);
            if (result.modelSteps == 1)
                result.heldCost = cost;
            if (motion_detail::drivenVelocityViolation(input_.controller.agent(),
                                                       source.velocity,
                                                       observed.observedAcceleration,
                                                       velocity,
                                                       input_.interval)
                != 0)
                return;
            ++result.feasible;
            if (!plan->constraint()->permitsSegment(observed.motion.state.transform.translation,
                                                    predicted.state.transform.translation,
                                                    plan->clearanceRadius()))
                return;
            ++result.permitted;
            if (cost < result.bestCost) {
                result.bestCost = cost;
                result.bestVelocity = velocity;
            }
        };
        evaluate(input_.control);
        for (float x : input_.grid)
            for (float y : input_.grid)
                for (float z : input_.grid) {
                    NavigationMotionControl sample;
                    sample.throttle = x;
                    sample.steering = y;
                    sample.lift = z;
                    evaluate(sample);
                }
        require(attempt.validateSource(input_.world, input_.time) == PhysicsBranchFailure::none,
                "diagnostic forecasts preserve their original closed source");
        return result;
    }
    const GroundJourneyObservationInput input_;
};
} // namespace rgn::test_lab::test::ground
