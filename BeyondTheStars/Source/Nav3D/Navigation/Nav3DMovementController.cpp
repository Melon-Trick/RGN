#include <BeyondTheStars/Nav3D/Navigation/Nav3DMovementController.h>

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

bool Nav3DMovementControllerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F &&
           std::isfinite(lookAheadDistance) &&
           lookAheadDistance >= waypointTolerance &&
           std::isfinite(slowdownDistance) && slowdownDistance > 0.0F;
}

bool Nav3DMovementState::valid() const noexcept {
    return position.finite() && velocity.finite() && forward.finite() &&
           up.finite() && forward.lengthSquared() > 1.0e-8F &&
           up.lengthSquared() > 1.0e-8F;
}

Nav3DMovementController::Nav3DMovementController(
    NavigationAgentProfile agent, Nav3DMovementControllerSettings settings)
    : agent_(agent), settings_(settings),
      follower_({settings.waypointTolerance, settings.lookAheadDistance,
                 agent.maximumSpeed, agent.maximumAcceleration,
                 settings.slowdownDistance}) {}

bool Nav3DMovementController::valid() const noexcept {
    return agent_.valid() && settings_.valid();
}

bool Nav3DMovementController::setPath(Path path) {
    return valid() && follower_.setPath(std::move(path));
}

void Nav3DMovementController::clear() noexcept {
    follower_.clear();
}

Nav3DMovementCommand Nav3DMovementController::update(
    const Nav3DMovementState& state, float deltaTime) {
    Nav3DMovementCommand result;
    if (!valid() || !state.valid() || !std::isfinite(deltaTime) ||
        deltaTime <= 0.0F)
        return result;

    const Nav3DDesiredMotion pathMotion = follower_.follow(
        state.position, state.velocity, deltaTime);
    if (!pathMotion.valid) return result;

    Vec3 requestedDirection = pathMotion.direction;
    if (requestedDirection.lengthSquared() < 1.0e-8F)
        requestedDirection = state.forward.normalized();
    if (agent_.moveOnlyInFacingDirection)
        requestedDirection = rotateTowards(
            state.forward, requestedDirection, state.up,
            agent_.maximumTurnRateRadians * deltaTime);

    const Vec3 requestedVelocity = requestedDirection * pathMotion.speed;
    Vec3 velocityDelta = requestedVelocity - state.velocity;
    const float maximumVelocityDelta = agent_.maximumAcceleration * deltaTime;
    if (velocityDelta.lengthSquared() >
        maximumVelocityDelta * maximumVelocityDelta)
        velocityDelta = velocityDelta.normalized() * maximumVelocityDelta;
    result.desiredVelocity = state.velocity + velocityDelta;
    result.desiredSpeed = result.desiredVelocity.length();
    result.desiredDirection = result.desiredSpeed > 1.0e-6F
                                  ? result.desiredVelocity / result.desiredSpeed
                                  : requestedDirection;
    result.desiredAcceleration = velocityDelta / deltaTime;
    result.desiredForward = requestedDirection;
    result.desiredUp = stabilizedUp(result.desiredForward, state.up);
    result.target = pathMotion.target;
    result.remainingDistance = pathMotion.remainingDistance;
    result.pathPointIndex = pathMotion.pathPointIndex;
    result.reachedPathEnd = pathMotion.reachedPathEnd;
    result.valid = result.desiredVelocity.finite() &&
                   result.desiredAcceleration.finite() &&
                   result.desiredForward.finite() && result.desiredUp.finite();
    return result;
}

} // namespace beyond_the_stars
