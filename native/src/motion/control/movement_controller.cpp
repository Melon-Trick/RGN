#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/following/arrival_speed.h>
#include <beyond_the_stars/motion/following/navigation_path_follower.h>
#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>
#include <beyond_the_stars/motion/following/steering_visibility.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory_tracker.h>
#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

#include "beyond_the_stars/motion/trajectory/smoothing_settings.h"

namespace beyond_the_stars {
namespace {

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

float adjacentCoordinate(float value, int direction) {
    if (direction == 0)
        return value;
    const float infinity = std::numeric_limits<float>::infinity();
    return std::nextafter(value, direction < 0 ? -infinity : infinity);
}

float roundingAccelerationReserve(Vec3 position, Vec3 velocity, float deltaTime) {
    const auto estimate = position + velocity * deltaTime;
    const Vec3 quantum{adjacentCoordinate(estimate.x, 1) - estimate.x,
                       adjacentCoordinate(estimate.y, 1) - estimate.y,
                       adjacentCoordinate(estimate.z, 1) - estimate.z};
    // Leave room for endpoint rounding and conversion back to velocity. This is
    // not a geometry tolerance: every repaired step still passes the exact oracle
    // and its acceleration/jerk are checked against the original agent limits.
    return 4 * quantum.length() / (deltaTime * deltaTime);
}

bool certifyRoundedStep(const MotionPlan& plan,
                        const NavigationAgentProfile& agent,
                        const MovementState& state,
                        Vec3 target,
                        float deltaTime,
                        bool terminal,
                        MovementCommand& command) {
    const auto* constraint = plan.constraint();
    auto next = state.position + command.desiredVelocity * deltaTime;
    // Once arrival has been accepted, sub-ULP braking may keep the same stored
    // position while velocity/acceleration converge to zero. Do not force a
    // representable extra displacement beyond the requested arrival tolerance.
    const bool roundedAway = !terminal && next == state.position && target != state.position
                             && command.desiredVelocity != Vec3{};
    if (!roundedAway && constraint->permitsSegment(state.position, next, plan.clearanceRadius()))
        return true;
    const auto originalNext = next;
    const auto targetDelta = target - state.position;
    const float targetDistance = targetDelta.length();
    if (targetDistance > 0) {
        const float travel = std::min(command.desiredVelocity.length() * deltaTime, targetDistance);
        next = travel == targetDistance ? target
                                        : state.position + targetDelta * (travel / targetDistance);
    }
    // Project the candidate onto the certified chord and inspect its adjacent
    // floating-point lattice (at most 8 * 27 endpoints, no allocations). Mixed
    // axes preserve an already feasible component, e.g. vertical acceleration.
    // Every candidate must make progress, obey the original dynamics limits and
    // pass the unchanged support oracle after re-integration. Otherwise refuse.
    const auto projectedNext = next;
    for (unsigned mask = 0; mask < 8; ++mask) {
        next = {mask & 1U ? projectedNext.x : originalNext.x,
                mask & 2U ? projectedNext.y : originalNext.y,
                mask & 4U ? projectedNext.z : originalNext.z};
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
                for (int z = -1; z <= 1; ++z) {
                    const Vec3 shifted{adjacentCoordinate(next.x, x),
                                       adjacentCoordinate(next.y, y),
                                       adjacentCoordinate(next.z, z)};
                    const auto velocity = (shifted - state.position) / deltaTime;
                    const auto acceleration = (velocity - state.velocity) / deltaTime;
                    const auto jerk = (acceleration - state.acceleration) / deltaTime;
                    if (distanceSquared(shifted, target) >= distanceSquared(state.position, target))
                        continue;
                    const float limit = dot(velocity - state.velocity, state.velocity) < 0
                                            ? agent.maximumDeceleration
                                            : agent.maximumAcceleration;
                    if (!velocity.finite() || !acceleration.finite() || !jerk.finite()
                        || velocity.length() > agent.maximumSpeed || acceleration.length() > limit
                        || jerk.length() > agent.maximumJerk
                        || !constraint->permitsSegment(state.position,
                                                       state.position + velocity * deltaTime,
                                                       plan.clearanceRadius()))
                        continue;
                    command.desiredVelocity = velocity;
                    command.desiredAcceleration = acceleration;
                    command.desiredJerk = jerk;
                    return true;
                }
    }
    return false;
}

NavigationDesiredMotion followTrajectory(const NavigationTrajectory& trajectory,
                                         const TrajectoryConstraint* constraint,
                                         float& cursor,
                                         const NavigationAgentProfile& agent,
                                         const MovementControllerSettings& settings,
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
    float closestDistance = cursor;
    float closestSquared = std::numeric_limits<float>::infinity();
    const auto searchStepCount =
        static_cast<std::size_t>(std::ceil((searchEnd - searchStart) / searchStep));
    for (std::size_t index = 0; index <= searchStepCount; ++index) {
        const float selected =
            std::min(searchEnd, searchStart + static_cast<float>(index) * searchStep);
        const auto sample = trajectory.sample(selected);
        if (!sample)
            continue;
        const float squared = distanceSquared(position, sample->position);
        if (squared < closestSquared) {
            closestSquared = squared;
            closestDistance = selected;
        }
    }
    cursor = std::max(cursor, closestDistance);
    const auto endpoint = trajectory.sample(length);
    if (!endpoint)
        return result;
    const float endpointDistance = distance(position, endpoint->position);
    // Endpoint proximity is ambiguous on loops and returning spans. Consume the
    // ordered arc before accepting arrival; a nearby endpoint cannot skip its prefix.
    if (length - cursor <= settings.waypointTolerance
        && endpointDistance <= settings.waypointTolerance) {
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
    result.remainingDistance = std::max(endpointDistance, length - cursor);
    const float slowdown =
        motion_detail::arrivalSpeedScale(result.remainingDistance, settings.slowdownDistance);
    float maximumSpeed = agent.maximumSpeed;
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
           && motionPlan.valid();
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
                                                                settings.slowdownDistance}),
      progressMonitor_(settings.progress) {}

bool MovementController::valid() const noexcept {
    return agent_.valid() && settings_.valid();
}

bool MovementController::setPath(Path path) {
    if (!valid() || !follower_.setPath(std::move(path)))
        return false;
    trajectory_.reset();
    motionPlan_.reset();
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
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
    braking_ = false;
    return true;
}

bool MovementController::setMotionPlan(MotionPlan plan) {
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
MovementController::updateStep(const MovementState& state, float deltaTime, bool anticipate) {
    MovementCommand result;
    if (!valid() || !state.valid() || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return result;

    NavigationDesiredMotion pathMotion;
    if (braking_) {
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
                                            state.position,
                                            state.velocity,
                                            deltaTime,
                                            anticipate)
                         : follower_.follow(state.position,
                                            state.velocity,
                                            deltaTime,
                                            motionPlan_ ? motionPlan_->constraint() : nullptr,
                                            motionPlan_ ? motionPlan_->clearanceRadius() : 0.0F,
                                            settings_.motionPlan.maximumSteeringRefinements);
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
    const Vec3 requestedVelocity = requestedDirection * requestedSpeed;
    const auto calculateStep = [&](float roundingAcceleration) {
        const Vec3 unconstrainedDelta = requestedVelocity - state.velocity;
        Vec3 velocityDelta = unconstrainedDelta;
        const bool braking = dot(unconstrainedDelta, state.velocity) < 0.0F;
        const float maximumVelocityDelta =
            std::max(0.F,
                     (braking ? agent_.maximumDeceleration : agent_.maximumAcceleration)
                         - roundingAcceleration)
            * deltaTime;
        if (velocityDelta.lengthSquared() > maximumVelocityDelta * maximumVelocityDelta)
            velocityDelta = velocityDelta.normalized() * maximumVelocityDelta;
        Vec3 requestedAcceleration = velocityDelta / deltaTime;
        if (braking_ || (motionPlan_ && motionPlan_->constraint())) {
            // Reserve velocity error for ramping acceleration back down under the
            // jerk bound. A pure acceleration clamp otherwise overshoots and oscillates.
            // a^2 / (2 J) is the velocity consumed by that ramp; retain a factor-two margin.
            const float jerkBrakingAcceleration =
                std::sqrt(agent_.maximumJerk * unconstrainedDelta.length());
            if (requestedAcceleration.length() > jerkBrakingAcceleration)
                requestedAcceleration =
                    requestedAcceleration.normalized(0) * jerkBrakingAcceleration;
        }
        Vec3 accelerationDelta = requestedAcceleration - state.acceleration;
        const float maximumAccelerationDelta =
            std::max(0.F, agent_.maximumJerk * deltaTime - roundingAcceleration);
        if (accelerationDelta.lengthSquared() > maximumAccelerationDelta * maximumAccelerationDelta)
            accelerationDelta = accelerationDelta.normalized() * maximumAccelerationDelta;
        result.desiredAcceleration = state.acceleration + accelerationDelta;
        result.desiredJerk = accelerationDelta / deltaTime;
        result.desiredVelocity = state.velocity + result.desiredAcceleration * deltaTime;
        if ((braking_ || pathMotion.reachedPathEnd) && requestedVelocity == Vec3{}
            && state.velocity != Vec3{} && result.desiredVelocity == state.velocity) {
            // Squared float norms can underflow for a residual velocity, leaving a nonzero
            // fixed point forever. Capture exact rest only when the actual discrete change
            // fits the original dynamics. Double hypot keeps this check nonzero without an
            // arbitrary velocity epsilon; normal moving commands keep their existing law.
            const auto acceleration = -state.velocity / deltaTime;
            const auto jerk = (acceleration - state.acceleration) / deltaTime;
            const auto magnitude = [](Vec3 value) {
                return std::hypot(double(value.x), double(value.y), double(value.z));
            };
            if (acceleration.finite() && jerk.finite()
                && magnitude(acceleration)
                       <= double(agent_.maximumDeceleration - roundingAcceleration)
                && magnitude(jerk)
                       <= double(agent_.maximumJerk - roundingAcceleration / deltaTime)) {
                result.desiredVelocity = {};
                result.desiredAcceleration = acceleration;
                result.desiredJerk = jerk;
            }
        }
    };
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
    calculateStep(reserved);
    if (motionPlan_ && motionPlan_->constraint()
        && !certifyRoundedStep(*motionPlan_,
                               agent_,
                               state,
                               pathMotion.target,
                               deltaTime,
                               pathMotion.reachedPathEnd,
                               result)) {
        // Try the full dynamics budget too; neither attempt weakens certification.
        if (reserved == 0)
            return {};
        calculateStep(0);
        if (!certifyRoundedStep(*motionPlan_,
                                agent_,
                                state,
                                pathMotion.target,
                                deltaTime,
                                pathMotion.reachedPathEnd,
                                result))
            return {};
    }
    result.desiredSpeed = result.desiredVelocity.length();
    // Only shorten a checkpoint when approaching a geometric target nearer than
    // that checkpoint. Slow avoidance/curvature-limited motion elsewhere must not
    // conceal a crowd deadlock under an ever-smaller progress requirement.
    const float progressSpeed =
        distance(state.position, pathMotion.target) < settings_.progress.minimumProgressDistance
            ? requestedSpeed
            : -1.F;
    if (!braking_)
        static_cast<void>(progressMonitor_.observe(pathMotion.remainingDistance,
                                                   pathMotion.pathPointIndex,
                                                   deltaTime,
                                                   !pathMotion.reachedPathEnd && requestedSpeed > 0,
                                                   progressSpeed,
                                                   false));
    result.desiredDirection = result.desiredSpeed > 1.0e-6F
                                  ? result.desiredVelocity / result.desiredSpeed
                                  : requestedDirection;
    result.desiredForward = requestedFacing;
    result.desiredUp = stabilizedUp(result.desiredForward, state.up);
    result.target = pathMotion.target;
    result.remainingDistance = pathMotion.remainingDistance;
    result.pathPointIndex = pathMotion.pathPointIndex;
    result.reachedPathEnd = pathMotion.reachedPathEnd;
    result.valid = result.desiredVelocity.finite() && result.desiredAcceleration.finite()
                   && result.desiredJerk.finite() && result.desiredForward.finite()
                   && result.desiredUp.finite();
    return result;
}

} // namespace beyond_the_stars
