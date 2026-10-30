#pragma once
#include <rgn/motion/control/movement_controller.h>

#include <algorithm>
#include <cmath>
#include <optional>
namespace rgn::motion_detail {
/// Next velocity can be exactly zero, followed by zero acceleration. Both
/// transitions keep the current position under semi-implicit integration.
/// Value calculation only: no body, source, cursor, publication or support grant.
struct ExactRestCapture {
    Vec3 acceleration;
    Vec3 jerk;
};
/// Valid finite observation, positive step and nonnegative finite limits required.
/// The returned derivatives use binary32 differences, not an epsilon or an
/// instantaneous stop. Certify the moving prefix independently before admission.
/// O(1) arithmetic/stack, no allocation, callbacks, rollout or retained storage;
/// integration, support certificates and reclamation retain their separate costs.
inline std::optional<ExactRestCapture> prepareExactRestCapture(
    Vec3 velocity, Vec3 acceleration, float maximumDeceleration, float maximumJerk, float step) {
    const auto stopAcceleration = -velocity / step;
    const auto stopJerk = (stopAcceleration - acceleration) / step;
    const auto magnitude = [](Vec3 value) {
        return std::hypot(double(value.x), double(value.y), double(value.z));
    };
    if (stopAcceleration.finite() && stopJerk.finite()
        && magnitude(stopAcceleration) <= double(maximumDeceleration)
        && magnitude(stopJerk) <= double(maximumJerk)
        && magnitude(stopAcceleration / step) <= double(maximumJerk))
        return ExactRestCapture{stopAcceleration, stopJerk};
    return std::nullopt;
}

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
        const auto capture =
            prepareExactRestCapture(state.velocity,
                                    state.acceleration,
                                    agent.maximumDeceleration - roundingAcceleration,
                                    agent.maximumJerk - roundingAcceleration / deltaTime,
                                    deltaTime);
        if (capture) {
            result.desiredVelocity = {};
            result.desiredAcceleration = capture->acceleration;
            result.desiredJerk = capture->jerk;
        }
    }
    return result;
}
} // namespace rgn::motion_detail
