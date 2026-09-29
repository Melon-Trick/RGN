#pragma once
#include <beyond_the_stars/motion/control/movement_controller.h>

#include <algorithm>
#include <cmath>
namespace beyond_the_stars::motion_detail {
/// Preferred velocity response, before either kinematic or physical execution certification.
inline MovementCommand shapeVelocityIntent(const NavigationAgentProfile& agent,
                                           const MovementState& state,
                                           Vec3 requestedVelocity,
                                           float deltaTime,
                                           float roundingAcceleration,
                                           bool damped,
                                           bool stopping) {
    MovementCommand result;

    const Vec3 unconstrainedDelta = requestedVelocity - state.velocity;
    Vec3 velocityDelta = unconstrainedDelta;
    const bool braking = dot(unconstrainedDelta, state.velocity) < 0.0F;
    const float maximumVelocityDelta =
        std::max(0.F,
                 (braking ? agent.maximumDeceleration : agent.maximumAcceleration)
                     - roundingAcceleration)
        * deltaTime;
    if (velocityDelta.lengthSquared() > maximumVelocityDelta * maximumVelocityDelta)
        velocityDelta = velocityDelta.normalized() * maximumVelocityDelta;
    Vec3 requestedAcceleration = velocityDelta / deltaTime;
    if (damped) {
        // Reserve velocity error for ramping acceleration back down under the
        // jerk bound. A pure acceleration clamp otherwise overshoots and oscillates.
        // a^2 / (2 J) is the velocity consumed by that ramp; retain a factor-two margin.
        const float jerkBrakingAcceleration =
            std::sqrt(agent.maximumJerk * unconstrainedDelta.length());
        if (requestedAcceleration.length() > jerkBrakingAcceleration)
            requestedAcceleration = requestedAcceleration.normalized(0) * jerkBrakingAcceleration;
    }
    Vec3 accelerationDelta = requestedAcceleration - state.acceleration;
    const float maximumAccelerationDelta =
        std::max(0.F, agent.maximumJerk * deltaTime - roundingAcceleration);
    if (accelerationDelta.lengthSquared() > maximumAccelerationDelta * maximumAccelerationDelta)
        accelerationDelta = accelerationDelta.normalized() * maximumAccelerationDelta;
    result.desiredAcceleration = state.acceleration + accelerationDelta;
    result.desiredJerk = accelerationDelta / deltaTime;
    result.desiredVelocity = state.velocity + result.desiredAcceleration * deltaTime;
    if (stopping && requestedVelocity == Vec3{} && state.velocity != Vec3{}) {
        // Cancellation can leave changing residual velocities or a subnormal fixed point.
        // Capture exact zero only when both this stop and the following acceleration release
        // fit the original dynamics. Double hypot avoids a velocity epsilon and underflow;
        // the ordinary command still receives the shared continuation/terrain certificate.
        const auto acceleration = -state.velocity / deltaTime;
        const auto jerk = (acceleration - state.acceleration) / deltaTime;
        const auto magnitude = [](Vec3 value) {
            return std::hypot(double(value.x), double(value.y), double(value.z));
        };
        if (acceleration.finite() && jerk.finite()
            && magnitude(acceleration) <= double(agent.maximumDeceleration - roundingAcceleration)
            && magnitude(jerk) <= double(agent.maximumJerk - roundingAcceleration / deltaTime)
            && magnitude(acceleration / deltaTime)
                   <= double(agent.maximumJerk - roundingAcceleration / deltaTime)) {
            result.desiredVelocity = {};
            result.desiredAcceleration = acceleration;
            result.desiredJerk = jerk;
        }
    }
    return result;
}
} // namespace beyond_the_stars::motion_detail
