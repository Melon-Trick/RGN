#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/velocity_envelope.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/motion/following/trajectory_projection.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_tracker.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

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
                        bool,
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
    if (targetDistance > 0) {
        const float travel = std::min(command.desiredVelocity.length() * deltaTime, targetDistance);
        next = travel == targetDistance ? target
                                        : state.position + targetDelta * (travel / targetDistance);
    }
    // Project the candidate onto the certified chord and inspect its adjacent
    // floating-point lattice (at most 8 * 729 endpoints, no allocations). Mixed
    // axes preserve an already feasible component, e.g. vertical acceleration.
    // Every candidate must make progress, obey the original dynamics limits and
    // pass the unchanged support oracle after re-integration. Otherwise refuse.
    const auto projectedNext = next;
    for (unsigned mask = 0; mask < 8; ++mask) {
        next = {mask & 1U ? projectedNext.x : originalNext.x,
                mask & 2U ? projectedNext.y : originalNext.y,
                mask & 4U ? projectedNext.z : originalNext.z};
        if (motion_detail::visitFloatLattice(next, 4, [&](Vec3 shifted) {
                const auto velocity = (shifted - state.position) / deltaTime;
                const auto acceleration = (velocity - state.velocity) / deltaTime;
                const auto jerk = (acceleration - state.acceleration) / deltaTime;
                if (distanceSquared(shifted, target) >= distanceSquared(state.position, target))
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

NavigationDesiredMotion followTrajectory(const NavigationTrajectory& trajectory,
                                         const TrajectoryConstraint* constraint,
                                         float& cursor,
                                         const NavigationAgentProfile& agent,
                                         const MovementControllerSettings& settings,
                                         bool finalDestination,
                                         Vec3 position,
                                         Vec3 currentVelocity,
                                         float deltaTime,
                                         bool anticipate) {
    NavigationDesiredMotion result;
    if (!trajectory.valid()
        || !motion_detail::steeringStartPermitted(
            constraint, position, trajectory.clearanceRadius()))
        return result;
    const float length = trajectory.length();
    // A successful retarget may shorten the arc below the old cursor. Keep the
    // projection interval ordered before converting its sample count to size_t.
    cursor = std::clamp(cursor, 0.0F, length);
    const float searchStart = std::max(0.0F, cursor - settings.lookAheadDistance);
    const float searchEnd = std::min(
        length, cursor + settings.lookAheadDistance * 2.0F + currentVelocity.length() * deltaTime);
    const float searchStep = std::max(0.025F, settings.lookAheadDistance / 24.0F);
    // Continuous geometric progress is independent of destination acceptance policy.
    // Sample-phase jumps otherwise disturb curvature anticipation and terminal braking.
    // Intermediate link endpoints still retain their waypoint approach contract below.
    cursor = std::max(cursor,
                      motion_detail::projectTrajectory(
                          trajectory, position, searchStart, searchEnd, searchStep, cursor));
    const auto endpoint = trajectory.sample(length);
    if (!endpoint)
        return result;
    const float endpointDistance = distance(position, endpoint->position);
    // Endpoint proximity is ambiguous on loops and returning spans. Consume the
    // ordered arc before accepting arrival; a nearby endpoint cannot skip its prefix.
    const float finalRadius = finalDestination ? settings.arrivalTolerance : 0.F;
    const float arrivalRadius = finalRadius > 0 ? finalRadius : settings.waypointTolerance;
    if (length - cursor <= arrivalRadius && endpointDistance <= arrivalRadius) {
        cursor = length;
        result.target = endpoint->position;
        result.facingDirection = endpoint->facing;
        result.hasFacingDirection = true;
        result.pathPointIndex = endpoint->segment;
        result.reachedPathEnd = true;
        result.valid = true;
        return result;
    }

    const auto target = motion_detail::visibleSteeringTarget(
        constraint,
        position,
        trajectory.clearanceRadius(),
        cursor,
        std::min(length, cursor + settings.lookAheadDistance),
        settings.motionPlan.maximumSteeringRefinements,
        [&](float distanceAlong) { return trajectory.sample(distanceAlong); });
    if (!target)
        return result;
    Vec3 direction = (target->position - position).normalized();
    if (direction.lengthSquared() < 0.5F)
        direction = target->tangent;
    // Exhausting the arc does not imply physical arrival (overshoot or a moved
    // endpoint). Keep braking tied to the distance still separating the agent.
    // Keep the distance to the actual endpoint. Braking toward the acceptance boundary
    // can asymptotically stop just outside it (and before the ordered curve cursor).
    // Once inside the final region, the ordinary bounded terminal braking takes over.
    result.remainingDistance = std::max(endpointDistance, length - cursor);
    const float slowdown =
        motion_detail::arrivalSpeedScale(result.remainingDistance, settings.slowdownDistance);
    float maximumSpeed = agent.maximumSpeed;
    // A predicted physical refusal makes a shortened visible chord a braking
    // target. Ordinary narrow corridors keep their existing cruise policy.
    if (anticipate && target->distance < std::min(length, cursor + settings.lookAheadDistance))
        maximumSpeed =
            std::min(maximumSpeed,
                     agent.maximumSpeed
                         * motion_detail::arrivalSpeedScale(distance(position, target->position),
                                                            settings.slowdownDistance));
    // A visible terminal chord ends at rest: endpoint curvature must not impose
    // an arbitrarily low cruise speed while returning from a small overshoot.
    if (target->position != endpoint->position && target->curvature > 1.0e-6F)
        maximumSpeed =
            std::min(maximumSpeed, std::sqrt(agent.maximumAcceleration / target->curvature));
    if (smoothingOptimizer(settings.motionPlan.smoothing.mode) != SmoothingOptimizer::none
        || result.remainingDistance <= settings.slowdownDistance || anticipate) {
        // Account for bends BEFORE the look-ahead target, with enough distance to brake.
        // A terminal look-ahead can already be on a straight final span while the body
        // is still crossing a bend. Finite-time arrival must not bypass that bend's cap.
        // The sampling budget is fixed; safety remains enforced by the retained swept oracle.
        const float horizon =
            std::min(length,
                     cursor + settings.lookAheadDistance
                         + currentVelocity.lengthSquared() / (2 * agent.maximumDeceleration));
        for (int i = 0; i <= 16; ++i) {
            const float along = std::lerp(cursor, horizon, static_cast<float>(i) / 16);
            const auto future = trajectory.sample(along);
            if (!future || future->curvature <= 1.e-6F)
                continue;
            const float lateralLimitSquared = agent.maximumAcceleration / future->curvature;
            maximumSpeed = std::min(
                maximumSpeed,
                std::sqrt(lateralLimitSquared + 2 * agent.maximumDeceleration * (along - cursor)));
        }
    }
    const Vec3 requestedVelocity = direction * (maximumSpeed * slowdown);
    result.speedLimit = maximumSpeed;
    Vec3 velocityDelta = requestedVelocity - currentVelocity;
    const float maximumDelta = agent.maximumAcceleration * deltaTime;
    if (velocityDelta.lengthSquared() > maximumDelta * maximumDelta)
        velocityDelta = velocityDelta.normalized() * maximumDelta;
    result.velocity = currentVelocity + velocityDelta;
    result.direction =
        result.velocity.lengthSquared() > 1.0e-8F ? result.velocity.normalized() : direction;
    result.facingDirection = target->facing;
    result.hasFacingDirection = true;
    result.acceleration = velocityDelta / deltaTime;
    result.speed = result.velocity.length();
    result.target = target->position;
    result.pathPointIndex = target->segment;
    result.valid = result.velocity.finite() && result.facingDirection.finite();
    return result;
}

} // namespace

bool MovementControllerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F
           && std::isfinite(lookAheadDistance) && lookAheadDistance >= waypointTolerance
           && std::isfinite(slowdownDistance) && slowdownDistance > 0.0F && progress.valid()
           && motionPlan.valid() && std::isfinite(arrivalTolerance) && arrivalTolerance >= 0.F;
}

bool MovementState::valid() const noexcept {
    return validSupportState(support) && position.finite() && velocity.finite()
           && acceleration.finite() && forward.finite() && up.finite()
           && forward.lengthSquared() > 1.0e-8F && up.lengthSquared() > 1.0e-8F;
}

MovementController::MovementController(NavigationAgentProfile agent,
                                       const MovementControllerSettings& settings)
    : agent_(std::move(agent)), settings_(settings), follower_({settings.waypointTolerance,
                                                                settings.lookAheadDistance,
                                                                agent_.maximumSpeed,
                                                                agent_.maximumAcceleration,
                                                                settings.slowdownDistance,
                                                                settings.arrivalTolerance}),
      progressMonitor_(settings.progress) {}

bool MovementController::valid() const noexcept {
    return agent_.valid() && settings_.valid();
}

bool MovementController::setPath(Path path) {
    if (!valid() || !follower_.setPath(std::move(path)))
        return false;
    trajectory_.reset();
    motionPlan_.reset();
    finalDestination_ = true;
    trajectoryCursor_ = 0.0F;
    progressMonitor_.reset();
    braking_ = false;
    return true;
}

bool MovementController::setTrajectory(NavigationTrajectory trajectory) {
    if (!valid() || !trajectory.valid() || !follower_.setPath(trajectory.sourcePath()))
        return false;
    trajectory_ = std::move(trajectory);
    motionPlan_.reset();
    finalDestination_ = true;
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
    braking_ = false;
    return true;
}

bool MovementController::setMotionPlan(MotionPlan plan, bool finalDestination) {
    if (plan.status() == MotionPlanStatus::invalid
        || plan.status() == MotionPlanStatus::incompatibleBody
        || plan.status() == MotionPlanStatus::invalidCorridor
        || plan.status() == MotionPlanStatus::requiresActionSplit || plan.segmentCount() != 1
        || !valid() || !follower_.setSharedPath(plan.sharedPath()))
        return false;
    trajectory_.reset();
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
    motionPlan_ = std::move(plan);
    finalDestination_ = finalDestination;
    braking_ = false;
    return true;
}

NavigationTrajectoryBuildStatus MovementController::retargetTrajectory(const Volume& volume,
                                                                       Vec3 destination) {
    if (!trajectory_)
        return NavigationTrajectoryBuildStatus::invalidPath;
    const auto status = trajectory_->retarget(volume, destination);
    if (status == NavigationTrajectoryBuildStatus::success) {
        static_cast<void>(follower_.setPath(trajectory_->sourcePath()));
        progressMonitor_.reset();
    }
    return status;
}

NavigationTrajectoryTrackingStatus MovementController::maintainTrajectory(const Volume& volume,
                                                                          Vec3 agentPosition,
                                                                          Vec3 targetPosition) {
    if (!trajectory_)
        return NavigationTrajectoryTrackingStatus::invalid;
    const auto status =
        trajectoryTracker_.update(*trajectory_, volume, agentPosition, targetPosition);
    if (status == NavigationTrajectoryTrackingStatus::retargeted) {
        static_cast<void>(follower_.setPath(trajectory_->sourcePath()));
        progressMonitor_.reset();
    }
    return status;
}

void MovementController::clear() noexcept {
    braking_ = false;
    follower_.clear();
    trajectory_.reset();
    motionPlan_.reset();
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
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

    NavigationDesiredMotion pathMotion;
    const bool independentBrake = purpose == StepIntent::supportBrake;
    if (independentBrake) {
        pathMotion = supportBrakeIntent(state,
                                        trajectory(),
                                        trajectoryCursor_,
                                        follower_,
                                        progressMonitor_.snapshot().pathPointIndex);
    } else if (braking_) {
        pathMotion.target = state.position;
        pathMotion.direction = state.forward;
        pathMotion.valid = true;
    } else {
        pathMotion = hasTrajectory()
                         ? followTrajectory(*trajectory(),
                                            motionPlan_ ? motionPlan_->constraint() : nullptr,
                                            trajectoryCursor_,
                                            agent_,
                                            settings_,
                                            finalDestination_,
                                            state.position,
                                            state.velocity,
                                            deltaTime,
                                            anticipate)
                         : follower_.follow(state.position,
                                            state.velocity,
                                            deltaTime,
                                            motionPlan_ ? motionPlan_->constraint() : nullptr,
                                            motionPlan_ ? motionPlan_->clearanceRadius() : 0.0F,
                                            settings_.motionPlan.maximumSteeringRefinements,
                                            finalDestination_);
    }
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
        // A discrete fallback may retain an indispensable corner. A fitted curve
        // already supplies a curvature speed cap; its moving look-ahead is not a stop.
        // The finite-time arrival law also applies to indispensable corners.
        // Actual acceleration and jerk remain bounded below.
        if (!hasTrajectory()) {
            requestedSpeed = std::min(
                requestedSpeed,
                pathMotion.speedLimit
                    * motion_detail::arrivalSpeedScale(targetDistance, settings_.slowdownDistance));
        }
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
    const auto requestedVelocity = terminalBraking ? Vec3{} : intent.desiredVelocity;
    const auto calculateStep = [&](float roundingAcceleration) {
        const auto shaped = motion_detail::shapeVelocityIntent(
            agent_,
            state,
            requestedVelocity,
            deltaTime,
            roundingAcceleration,
            braking_ || (motionPlan_ && motionPlan_->constraint()),
            braking_ || terminalBraking || intent.reachedPathEnd);
        result.desiredVelocity = shaped.desiredVelocity;
        result.desiredAcceleration = shaped.desiredAcceleration;
        result.desiredJerk = shaped.desiredJerk;
    };
    calculateStep(0);
    if (!motion_detail::enforceVelocityEnvelope(agent_, state, deltaTime, result))
        return {};
    if (motionPlan_ && motionPlan_->constraint()
        && !certifyRoundedStep(
            *motionPlan_, agent_, state, intent.target, deltaTime, intent.reachedPathEnd, result)) {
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
        if (!certifyRoundedStep(*motionPlan_,
                                agent_,
                                state,
                                intent.target,
                                deltaTime,
                                intent.reachedPathEnd,
                                result))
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
