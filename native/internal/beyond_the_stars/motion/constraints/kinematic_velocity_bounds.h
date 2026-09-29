#pragma once
#include <beyond_the_stars/motion/constraints/velocity_projection.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
namespace beyond_the_stars::motion_detail {
/// One step of the same maximal-jerk decay used by the discrete continuation certificate.
inline Vec3 brakingVelocity(Vec3 velocity, Vec3 acceleration, float maximumJerk, float step) {
    const double magnitude = std::hypot(static_cast<double>(acceleration.x),
                                        static_cast<double>(acceleration.y),
                                        static_cast<double>(acceleration.z));
    const float decay =
        magnitude > 0
            ? static_cast<float>(std::max(
                  0.,
                  1. - static_cast<double>(maximumJerk) * static_cast<double>(step) / magnitude))
            : 0.F;
    return velocity + acceleration * (decay * step);
}
/// Conservative continuation envelope. The acceleration sphere uses min(acceleration,braking),
/// so geometric decay of the next acceleration stays valid when its sign relative to velocity
/// changes. Validated finite nonnegative limits and positive step are required by the caller.
inline std::array<VelocityBall, 4> kinematicVelocityBalls(Vec3 velocity,
                                                          Vec3 acceleration,
                                                          float maximumSpeed,
                                                          float maximumAcceleration,
                                                          float maximumDeceleration,
                                                          float maximumJerk,
                                                          float step) {
    const double dt = static_cast<double>(step);
    const auto jerkCentre = velocity + acceleration * step;
    const double horizon =
        maximumJerk > 0
            ? std::max(dt,
                       static_cast<double>(std::max(maximumAcceleration, maximumDeceleration))
                           / static_cast<double>(maximumJerk))
            : std::numeric_limits<double>::infinity();
    const double fraction = dt / horizon;
    return {
        VelocityBall{{}, static_cast<double>(maximumSpeed)},
        VelocityBall{velocity,
                     static_cast<double>(std::min(maximumAcceleration, maximumDeceleration)) * dt},
        VelocityBall{jerkCentre, static_cast<double>(maximumJerk) * dt * dt},
        VelocityBall{velocity * static_cast<float>(1. - fraction),
                     static_cast<double>(maximumSpeed) * fraction}};
}
/// Recertifies the actual float update independently of rounded sphere centres.
inline bool permitsKinematicVelocity(Vec3 next,
                                     Vec3 velocity,
                                     Vec3 acceleration,
                                     float maximumSpeed,
                                     float maximumAcceleration,
                                     float maximumDeceleration,
                                     float maximumJerk,
                                     float step) noexcept {
    if (!next.finite() || !(step > 0))
        return false;
    const auto change = (next - velocity) / step;
    const auto jerk = (change - acceleration) / step;
    const auto limit = std::min(maximumDeceleration, maximumAcceleration);
    const auto magnitude = [](Vec3 value) {
        return std::hypot(static_cast<double>(value.x),
                          static_cast<double>(value.y),
                          static_cast<double>(value.z));
    };
    if (maximumJerk == 0)
        return change == Vec3{} && acceleration == Vec3{}
               && magnitude(next) <= static_cast<double>(maximumSpeed);
    const double accelerationMagnitude = magnitude(change);
    if (!change.finite() || !jerk.finite() || accelerationMagnitude > static_cast<double>(limit)
        || magnitude(next) > static_cast<double>(maximumSpeed)
        || magnitude(jerk) > static_cast<double>(maximumJerk))
        return false;
    // Reduce the next acceleration by J*dt at each following step, then hold zero.
    // All resulting velocities lie on [next, endpoint]. Its endpoints therefore
    // certify the whole continuation, without reserving the maximum acceleration
    // when the actual acceleration is much smaller.
    const double changePerStep = static_cast<double>(maximumJerk) * static_cast<double>(step);
    const double steps = std::floor(accelerationMagnitude / changePerStep);
    if (!std::isfinite(steps))
        return false;
    const double horizon =
        accelerationMagnitude > 0
            ? static_cast<double>(step)
                  * (steps - (changePerStep / accelerationMagnitude) * steps * (steps + 1) * .5)
            : 0;
    const double future =
        std::hypot(static_cast<double>(next.x) + static_cast<double>(change.x) * horizon,
                   static_cast<double>(next.y) + static_cast<double>(change.y) * horizon,
                   static_cast<double>(next.z) + static_cast<double>(change.z) * horizon);
    return future <= static_cast<double>(maximumSpeed);
}
} // namespace beyond_the_stars::motion_detail
