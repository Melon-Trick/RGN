#include <BeyondTheStars/Navigation/Runtime/MovementController.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace beyond_the_stars {
namespace {

Vec3 orthogonalAxis(Vec3 direction, Vec3 preferredUp) noexcept {
    Vec3 axis = cross(direction, preferredUp).normalized();
    if (axis.lengthSquared() > 0.5F) return axis;
    const Vec3 basis = std::abs(direction.x) < 0.8F
                           ? Vec3{1.0F, 0.0F, 0.0F}
                           : Vec3{0.0F, 1.0F, 0.0F};
    return cross(direction, basis).normalized();
}

Vec3 rotateTowards(
    Vec3 current, Vec3 target, Vec3 up, float maximumAngle) noexcept {
    current = current.normalized();
    target = target.normalized();
    const float cosine = std::clamp(dot(current, target), -1.0F, 1.0F);
    const float angle = std::acos(cosine);
    if (angle <= maximumAngle || angle <= 1.0e-6F) return target;
    Vec3 axis = cross(current, target).normalized();
    if (axis.lengthSquared() < 0.5F) axis = orthogonalAxis(current, up);
    const float applied = std::min(angle, maximumAngle);
    const float sine = std::sin(applied);
    const float rotatedCosine = std::cos(applied);
    return (current * rotatedCosine + cross(axis, current) * sine +
            axis * (dot(axis, current) * (1.0F - rotatedCosine))).normalized();
}

Vec3 stabilizedUp(Vec3 forward, Vec3 preferredUp) noexcept {
    forward = forward.normalized();
    Vec3 result = preferredUp - forward * dot(preferredUp, forward);
    if (result.lengthSquared() < 1.0e-8F)
        result = cross(orthogonalAxis(forward, preferredUp), forward);
    return result.normalized();
}

} // namespace

bool MovementControllerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F &&
           std::isfinite(lookAheadDistance) &&
           lookAheadDistance >= waypointTolerance &&
           std::isfinite(slowdownDistance) && slowdownDistance > 0.0F;
}

bool MovementState::valid() const noexcept {
    return position.finite() && velocity.finite() && acceleration.finite() &&
           forward.finite() &&
           up.finite() && forward.lengthSquared() > 1.0e-8F &&
           up.lengthSquared() > 1.0e-8F;
}

MovementController::MovementController(
    NavigationAgentProfile agent, MovementControllerSettings settings)
    : agent_(agent), settings_(settings),
      follower_({settings.waypointTolerance, settings.lookAheadDistance,
                 agent.maximumSpeed, agent.maximumAcceleration,
                 settings.slowdownDistance}) {}

bool MovementController::valid() const noexcept {
    return agent_.valid() && settings_.valid();
}

bool MovementController::setPath(Path path) {
    return valid() && follower_.setPath(std::move(path));
}

void MovementController::clear() noexcept {
    follower_.clear();
}

MovementCommand MovementController::update(
    const MovementState& state, float deltaTime) {
    MovementCommand result;
    if (!valid() || !state.valid() || !std::isfinite(deltaTime) ||
        deltaTime <= 0.0F)
        return result;

    const NavigationDesiredMotion pathMotion = follower_.follow(
        state.position, state.velocity, deltaTime);
    if (!pathMotion.valid) return result;

    Vec3 requestedDirection = pathMotion.direction;
    if (requestedDirection.lengthSquared() < 1.0e-8F)
        requestedDirection = state.forward.normalized();
    Vec3 requestedFacing = pathMotion.facingDirection;
    if (requestedFacing.lengthSquared() < 1.0e-8F)
        requestedFacing = requestedDirection;
    if (agent_.moveOnlyInFacingDirection || pathMotion.hasFacingDirection)
        requestedFacing = rotateTowards(
            state.forward, requestedFacing, state.up,
            agent_.maximumTurnRateRadians * deltaTime);
    if (agent_.moveOnlyInFacingDirection) requestedDirection = requestedFacing;

    const Vec3 requestedVelocity = requestedDirection * pathMotion.speed;
    const Vec3 unconstrainedDelta = requestedVelocity - state.velocity;
    Vec3 velocityDelta = unconstrainedDelta;
    const bool braking = dot(unconstrainedDelta, state.velocity) < 0.0F;
    const float maximumVelocityDelta =
        (braking ? agent_.maximumDeceleration : agent_.maximumAcceleration) *
        deltaTime;
    if (velocityDelta.lengthSquared() >
        maximumVelocityDelta * maximumVelocityDelta)
        velocityDelta = velocityDelta.normalized() * maximumVelocityDelta;
    Vec3 requestedAcceleration = velocityDelta / deltaTime;
    Vec3 accelerationDelta = requestedAcceleration - state.acceleration;
    const float maximumAccelerationDelta = agent_.maximumJerk * deltaTime;
    if (accelerationDelta.lengthSquared() >
        maximumAccelerationDelta * maximumAccelerationDelta)
        accelerationDelta =
            accelerationDelta.normalized() * maximumAccelerationDelta;
    result.desiredAcceleration = state.acceleration + accelerationDelta;
    result.desiredJerk = accelerationDelta / deltaTime;
    result.desiredVelocity =
        state.velocity + result.desiredAcceleration * deltaTime;
    result.desiredSpeed = result.desiredVelocity.length();
    result.desiredDirection = result.desiredSpeed > 1.0e-6F
                                  ? result.desiredVelocity / result.desiredSpeed
                                  : requestedDirection;
    result.desiredForward = requestedFacing;
    result.desiredUp = stabilizedUp(result.desiredForward, state.up);
    result.target = pathMotion.target;
    result.remainingDistance = pathMotion.remainingDistance;
    result.pathPointIndex = pathMotion.pathPointIndex;
    result.reachedPathEnd = pathMotion.reachedPathEnd;
    result.valid = result.desiredVelocity.finite() &&
                   result.desiredAcceleration.finite() &&
                   result.desiredJerk.finite() &&
                   result.desiredForward.finite() && result.desiredUp.finite();
    return result;
}

} // namespace beyond_the_stars
