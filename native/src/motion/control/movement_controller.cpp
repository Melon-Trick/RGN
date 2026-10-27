#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/velocity_envelope.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/following/tracking_intent.h>
#include <rgn/motion/following/trajectory_tracking.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "rgn/motion/constraints/kinematic_velocity_bounds.h"
#include "rgn/motion/trajectory/smoothing_settings.h"

namespace rgn {
namespace {

/// Build stop metadata without choosing a route target or advancing ordered progress.
/// The caller validates state/controller; the shared physical step still certifies the
/// complete command. With P path points and S retained curve arc samples, the discrete
/// cached suffix is O(1), the fitted endpoint sample O(log S), auxiliary/retained memory
/// O(1). No route scan/copy, allocation or terrain callback occurs here; certification,
/// host queries and lifetime reclamation keep their separate costs. This is an intent
/// state transition, not another selectable steering algorithm or arrival certificate.
NavigationDesiredMotion supportBrakeIntent(const MovementState& state,
                                           const NavigationTrajectory* curve,
                                           float cursor,
                                           const NavigationPathFollower& follower,
                                           std::size_t pathPointIndex) noexcept {
    NavigationDesiredMotion result;
    result.target = state.position;
    result.direction = state.forward;
    result.pathPointIndex = pathPointIndex;
    if (curve) {
        const auto endpoint = curve->sample(curve->length());
        if (!endpoint)
            return {};
        result.remainingDistance =
            std::max(curve->length() - std::clamp(cursor, 0.F, curve->length()),
                     distance(state.position, endpoint->position));
    } else {
        result.remainingDistance = follower.remainingDistance(state.position);
    }
    result.valid = true;
    return result;
}

Vec3 orthogonalAxis(Vec3 direction, Vec3 preferredUp) noexcept {
    Vec3 axis = cross(direction, preferredUp).normalized();
    if (axis.lengthSquared() > 0.5F)
        return axis;
    const Vec3 basis =
        std::abs(direction.x) < 0.8F ? Vec3{1.0F, 0.0F, 0.0F} : Vec3{0.0F, 1.0F, 0.0F};
    return cross(direction, basis).normalized();
}

Vec3 rotateTowards(Vec3 current, Vec3 target, Vec3 up, float maximumAngle) noexcept {
    current = current.normalized();
    target = target.normalized();
    const float cosine = std::clamp(dot(current, target), -1.0F, 1.0F);
    const float angle = std::acos(cosine);
    if (angle <= maximumAngle || angle <= 1.0e-6F)
        return target;
    Vec3 axis = cross(current, target).normalized();
    if (axis.lengthSquared() < 0.5F)
        axis = orthogonalAxis(current, up);
    const float applied = std::min(angle, maximumAngle);
    const float sine = std::sin(applied);
    const float rotatedCosine = std::cos(applied);
    return (current * rotatedCosine + cross(axis, current) * sine
            + axis * (dot(axis, current) * (1.0F - rotatedCosine)))
        .normalized();
}

Vec3 stabilizedUp(Vec3 forward, Vec3 preferredUp) noexcept {
    forward = forward.normalized();
    Vec3 result = preferredUp - forward * dot(preferredUp, forward);
    if (result.lengthSquared() < 1.0e-8F)
        result = cross(orthogonalAxis(forward, preferredUp), forward);
    return result.normalized();
}

using motion_detail::roundingAccelerationReserve;

bool certifyRoundedStep(const MotionPlan& plan,
                        const NavigationAgentProfile& agent,
                        const MovementState& state,
                        Vec3 target,
                        float deltaTime,
                        bool stopping,
                        MovementCommand& command) {
    const auto* constraint = plan.constraint();
    auto next = integrateKinematicPosition(state.position, command.desiredVelocity, deltaTime);
    // Physical derivatives belong to the integrator state. World-coordinate
    // quantization is certified separately and never differentiated into jerk.
    if (permitsKinematicPosition(state.position, command.desiredVelocity, deltaTime, next)
        && motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                   state.velocity,
                                                   state.acceleration,
                                                   agent.maximumSpeed,
                                                   agent.maximumAcceleration,
                                                   agent.maximumDeceleration,
                                                   agent.maximumJerk,
                                                   deltaTime)
        && constraint->permitsSegment(state.position, next, plan.clearanceRadius())) {
        command.desiredAcceleration = (command.desiredVelocity - state.velocity) / deltaTime;
        command.desiredJerk = (command.desiredAcceleration - state.acceleration) / deltaTime;
        return true;
    }
    const auto originalNext = next;
    const auto targetDelta = target - state.position;
    const float targetDistance = targetDelta.length();
    // Tracking repairs must approach their geometric target. A stopping intent
    // instead owns a physical response, not a destination at the current pose:
    // requiring progress toward that pose rejects every nonzero braking step.
    // Keep the old zero-distance fast refusal for tracking only. Stopping repairs
    // the rounded response in its existing local stencil, without redirecting it
    // toward the path preview. Safety still comes solely from the same dynamics
    // and retained swept-support certificates; this does not declare arrival.
    if (!stopping && distanceSquared(state.position, target) == 0.F)
        return false;
    if (!stopping && targetDistance > 0) {
        const float travel = std::min(command.desiredVelocity.length() * deltaTime, targetDistance);
        next = travel == targetDistance ? target
                                        : state.position + targetDelta * (travel / targetDistance);
    }
    // For lattice extent L, tracking retains its M=8 mixed-axis grids:
    // O(M*(2L+1)^3) candidate checks. Stopping has one response endpoint, so
    // O((2L+1)^3) checks suffice, at most the existing 729 at L=4; repeating its
    // eight identical grids would add no geometric candidate. The helper uses
    // O(L) stack for two rows of 2L+1 floats and O(1) retained storage, with no
    // heap allocation. L is the existing fixed extent. Certificates may call the support
    // oracle and retain its own geometry/allocation/reclamation cost. No CPU gain
    // is claimed: this enables a previously refused physical repair, and every
    // failed candidate still consumes its actual work. Bounds/tolerances and
    // traversal order within each existing stencil remain unchanged.
    const auto projectedNext = next;
    const unsigned masks = stopping ? 1U : 8U;
    for (unsigned mask = 0; mask < masks; ++mask) {
        next = {mask & 1U ? projectedNext.x : originalNext.x,
                mask & 2U ? projectedNext.y : originalNext.y,
                mask & 4U ? projectedNext.z : originalNext.z};
        if (motion_detail::visitFloatLattice<motion_detail::physicalStepRepairExtent>(
                next, [&](Vec3 shifted) {
                    const auto velocity = (shifted - state.position) / deltaTime;
                    const auto acceleration = (velocity - state.velocity) / deltaTime;
                    const auto jerk = (acceleration - state.acceleration) / deltaTime;
                    if (!stopping
                        && distanceSquared(shifted, target)
                               >= distanceSquared(state.position, target))
                        return false;
                    if (!motion_detail::permitsKinematicVelocity(velocity,
                                                                 state.velocity,
                                                                 state.acceleration,
                                                                 agent.maximumSpeed,
                                                                 agent.maximumAcceleration,
                                                                 agent.maximumDeceleration,
                                                                 agent.maximumJerk,
                                                                 deltaTime)
                        || !constraint->permitsSegment(state.position,
                                                       state.position + velocity * deltaTime,
                                                       plan.clearanceRadius()))
                        return false;
                    command.desiredVelocity = velocity;
                    command.desiredAcceleration = acceleration;
                    command.desiredJerk = jerk;
                    return true;
                }))
            return true;
    }
    return false;
}

} // namespace

bool MovementControllerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F
           && std::isfinite(lookAheadDistance) && lookAheadDistance >= waypointTolerance
           && std::isfinite(slowdownDistance) && slowdownDistance > 0.0F && progress.valid()
           && motionPlan.valid() && validMovementPredictionMode(predictionMode)
           && std::isfinite(arrivalTolerance) && arrivalTolerance >= 0.F;
}

bool MovementState::valid() const noexcept {
    return validSupportState(support) && position.finite() && velocity.finite()
           && acceleration.finite() && forward.finite() && up.finite()
           && forward.lengthSquared() > 1.0e-8F && up.lengthSquared() > 1.0e-8F;
}

bool MovementController::valid() const noexcept {
    return agent_.valid() && settings_.valid();
}

MovementCommand
MovementController::followIntent(const MovementState& state, float deltaTime, bool anticipate) {
    return makeIntent(state, deltaTime, anticipate, StepIntent::tracking);
}
MovementCommand MovementController::makeIntent(const MovementState& state,
                                               float deltaTime,
                                               bool anticipate,
                                               StepIntent purpose) {
    MovementCommand result;
    if (!valid() || !state.valid() || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return result;

    motion_detail::TrackingIntent tracking;
    const bool independentBrake = purpose == StepIntent::supportBrake;
    if (independentBrake) {
        tracking.motion = supportBrakeIntent(state,
                                             trajectory(),
                                             trajectoryCursor_,
                                             follower_,
                                             progressMonitor_.snapshot().pathPointIndex);
    } else if (braking_) {
        tracking.motion.target = state.position;
        tracking.motion.direction = state.forward;
        tracking.motion.valid = true;
    } else {
        tracking =
            hasTrajectory()
                ? motion_detail::TrajectoryTrackingProducer::follow(
                      *trajectory(),
                      motionPlan_ ? motionPlan_->constraint() : nullptr,
                      trajectoryCursor_,
                      {agent_.maximumSpeed, agent_.maximumAcceleration, agent_.maximumDeceleration},
                      {settings_.waypointTolerance,
                       settings_.lookAheadDistance,
                       settings_.slowdownDistance,
                       settings_.arrivalTolerance,
                       settings_.motionPlan.maximumSteeringRefinements,
                       smoothingOptimizer(settings_.motionPlan.smoothing.mode)
                           != SmoothingOptimizer::none},
                      finalDestination_,
                      state.position,
                      state.velocity,
                      deltaTime,
                      anticipate)
                : motion_detail::PathTrackingProducer::follow(
                      follower_,
                      state.position,
                      state.velocity,
                      deltaTime,
                      motionPlan_ ? motionPlan_->constraint() : nullptr,
                      motionPlan_ ? motionPlan_->clearanceRadius() : 0.0F,
                      settings_.motionPlan.maximumSteeringRefinements,
                      finalDestination_);
    }
    const auto& pathMotion = tracking.motion;
    if (!pathMotion.valid)
        return result;

    Vec3 requestedDirection = pathMotion.direction;
    // The follower exposes a filtered preview. Apply dynamics once, from the
    // geometric target and route speed, using the host's observed acceleration.
    if (motionPlan_ && motionPlan_->constraint() && !pathMotion.reachedPathEnd)
        requestedDirection = (pathMotion.target - state.position).normalized(0);
    if (requestedDirection.lengthSquared() < 1.0e-8F)
        requestedDirection = state.forward.normalized();
    Vec3 requestedFacing = pathMotion.facingDirection;
    if (requestedFacing.lengthSquared() < 1.0e-8F)
        requestedFacing = requestedDirection;
    if (agent_.moveOnlyInFacingDirection || pathMotion.hasFacingDirection)
        requestedFacing = rotateTowards(
            state.forward, requestedFacing, state.up, agent_.maximumTurnRateRadians * deltaTime);
    if (agent_.moveOnlyInFacingDirection)
        requestedDirection = requestedFacing;

    float requestedSpeed = pathMotion.speed;
    if (motionPlan_ && motionPlan_->constraint()) {
        const float targetDistance = distance(state.position, pathMotion.target);
        requestedSpeed = pathMotion.reachedPathEnd
                             ? 0.F
                             : pathMotion.speedLimit
                                   * motion_detail::arrivalSpeedScale(pathMotion.remainingDistance,
                                                                      settings_.slowdownDistance);
        // Additional geometric limits belong to the selected tracking producer.
        // The consumer composes the bound without guessing its policy from the
        // curve representation. Physical dynamics/certification remain below.
        requestedSpeed = std::min(requestedSpeed, tracking.approachSpeedLimit());
        requestedSpeed = std::min(requestedSpeed, targetDistance / deltaTime);
    }
    Vec3 requestedVelocity = requestedDirection * requestedSpeed;
    if (motionPlan_ && motionPlan_->constraint() && !pathMotion.reachedPathEnd && !braking_
        && !independentBrake) {
        requestedVelocity = representableProgressVelocity(
            state.position,
            requestedVelocity,
            std::min({agent_.maximumSpeed,
                      pathMotion.speedLimit,
                      distance(state.position, pathMotion.target) / deltaTime}),
            deltaTime);
        requestedSpeed = requestedVelocity.length();
    }
    result.desiredVelocity = requestedVelocity;
    result.desiredDirection = requestedDirection;
    result.desiredSpeed = requestedSpeed;
    result.desiredForward = requestedFacing;
    result.desiredUp = stabilizedUp(requestedFacing, state.up);
    result.target = pathMotion.target;
    result.remainingDistance = pathMotion.remainingDistance;
    result.pathPointIndex = pathMotion.pathPointIndex;
    result.reachedPathEnd = pathMotion.reachedPathEnd;
    result.valid =
        requestedVelocity.finite() && result.desiredForward.finite() && result.desiredUp.finite();
    return result;
}

MovementCommand MovementController::updateStep(const MovementState& state,
                                               float deltaTime,
                                               bool anticipate,
                                               bool terminalBraking) {
    return applyStep(state,
                     deltaTime,
                     anticipate,
                     terminalBraking ? StepIntent::terminalBrake : StepIntent::tracking);
}
MovementCommand MovementController::applyStep(const MovementState& state,
                                              float deltaTime,
                                              bool anticipate,
                                              StepIntent purpose) {
    const auto intent = makeIntent(state, deltaTime, anticipate, purpose);
    if (!intent.valid)
        return {};
    auto result = intent;
    const bool terminalBraking = purpose != StepIntent::tracking;
    const bool stopping = braking_ || terminalBraking || intent.reachedPathEnd;
    const auto requestedVelocity = terminalBraking ? Vec3{} : intent.desiredVelocity;
    const auto calculateStep = [&](float roundingAcceleration) {
        const auto shaped = motion_detail::shapeVelocityIntent(
            agent_,
            state,
            requestedVelocity,
            deltaTime,
            roundingAcceleration,
            braking_ || (motionPlan_ && motionPlan_->constraint()),
            stopping);
        result.desiredVelocity = shaped.desiredVelocity;
        result.desiredAcceleration = shaped.desiredAcceleration;
        result.desiredJerk = shaped.desiredJerk;
    };
    calculateStep(0);
    if (!motion_detail::enforceVelocityEnvelope(agent_, state, deltaTime, result))
        return {};
    if (motionPlan_ && motionPlan_->constraint()
        && !certifyRoundedStep(
            *motionPlan_, agent_, state, intent.target, deltaTime, stopping, result)) {
        // Reserve numerical headroom only when the nominal physical step needs geometric repair.
        const float roundingReserve =
            motionPlan_ && motionPlan_->constraint()
                ? roundingAccelerationReserve(state.position, state.velocity, deltaTime)
                : 0.F;
        // Numerical headroom must remain a small perturbation of steering, not a
        // world-origin-dependent reduction of the physical model. Keep at least
        // 31/32 of both acceleration and jerk available. Larger lattice errors use
        // the nominal command and exact repair/refusal instead of freezing motion.
        const float headroom = std::min({agent_.maximumAcceleration,
                                         agent_.maximumDeceleration,
                                         agent_.maximumJerk * deltaTime})
                               / 32.F;
        const float reserved = roundingReserve <= headroom ? roundingReserve : 0.F;
        if (reserved == 0)
            return {};
        calculateStep(reserved);
        if (!motion_detail::enforceVelocityEnvelope(agent_, state, deltaTime, result))
            return {};
        if (!certifyRoundedStep(
                *motionPlan_, agent_, state, intent.target, deltaTime, stopping, result))
            return {};
    }
    result.desiredSpeed = result.desiredVelocity.length();
    if (purpose == StepIntent::supportBrake) {
        // A stop request is not evidence that route progress was intentionally
        // disabled. Keep the fixed-distance checkpoint (expectedSpeed=0), with
        // no waypoint advance, so a certified hold still reaches the user's
        // stall timeout. The monitor update is O(1), allocation-free; it uses
        // the retained route remainder rather than an invented target distance.
        if (!braking_)
            static_cast<void>(progressMonitor_.observe(
                intent.remainingDistance, intent.pathPointIndex, deltaTime, true, 0.F, false));
    } else {
        recordIntent(state, intent, deltaTime);
    }
    result.desiredDirection = result.desiredSpeed > 1.0e-6F
                                  ? result.desiredVelocity / result.desiredSpeed
                                  : intent.desiredDirection;
    result.desiredForward = intent.desiredForward;
    result.desiredUp = stabilizedUp(result.desiredForward, state.up);
    result.target = intent.target;
    result.remainingDistance = intent.remainingDistance;
    result.pathPointIndex = intent.pathPointIndex;
    result.reachedPathEnd = intent.reachedPathEnd;
    result.valid = result.desiredVelocity.finite() && result.desiredAcceleration.finite()
                   && result.desiredJerk.finite() && result.desiredForward.finite()
                   && result.desiredUp.finite();
    return result;
}

void MovementController::recordIntent(const MovementState& state,
                                      const MovementCommand& intent,
                                      float deltaTime) {
    // Only shorten a checkpoint when approaching a geometric target nearer than
    // that checkpoint. Slow avoidance/curvature-limited motion elsewhere must not
    // conceal a crowd deadlock under an ever-smaller progress requirement.
    const float progressSpeed =
        distance(state.position, intent.target) < settings_.progress.minimumProgressDistance
            ? intent.desiredSpeed
            : -1.F;
    if (!braking_)
        static_cast<void>(
            progressMonitor_.observe(intent.remainingDistance,
                                     intent.pathPointIndex,
                                     deltaTime,
                                     !intent.reachedPathEnd && intent.desiredSpeed > 0,
                                     progressSpeed,
                                     false));
}

} // namespace rgn
