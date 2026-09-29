#pragma once
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>

#include <cmath>
#include <limits>
#include <optional>
namespace beyond_the_stars::motion_detail {
inline double drivenVelocityViolation(
    const NavigationAgentProfile& limits, Vec3 previous, Vec3 acceleration, Vec3 next, float dt) {
    const auto change = (next - previous) / dt;
    const auto jerk = (change - acceleration) / dt;
    const auto magnitude = [](Vec3 v) { return std::hypot(double(v.x), double(v.y), double(v.z)); };
    const double accelerationLimit =
        double(dot(next - previous, previous) < 0 ? limits.maximumDeceleration
                                                  : limits.maximumAcceleration);
    if (!next.finite() || !change.finite() || !jerk.finite())
        return std::numeric_limits<double>::infinity();
    const double v = std::max(0., magnitude(next) - double(limits.maximumSpeed));
    const double a = std::max(0., magnitude(change) - accelerationLimit) * double(dt);
    const double j =
        std::max(0., magnitude(jerk) - double(limits.maximumJerk)) * double(dt) * double(dt);
    // Necessary continuation bound: along the current velocity axis, even maximal
    // opposing jerk cannot remove this acceleration sooner than these discrete ticks.
    const double speed = magnitude(next);
    const double radial =
        speed > 0 ? (double(change.x) * double(next.x) + double(change.y) * double(next.y)
                     + double(change.z) * double(next.z))
                        / speed
                  : 0;
    const double decrement = double(limits.maximumJerk) * double(dt);
    const double ticks = std::max(0., std::ceil(radial / decrement) - 1);
    const double unavoidable = double(dt) * (ticks * radial - decrement * ticks * (ticks + 1) / 2);
    const double continuation = std::max(0., speed + unavoidable - double(limits.maximumSpeed));
    return v * v + a * a + j * j + continuation * continuation;
}
inline bool permitsDrivenVelocity(
    const NavigationAgentProfile& limits, Vec3 previous, Vec3 acceleration, Vec3 next, float dt) {
    return drivenVelocityViolation(limits, previous, acceleration, next, dt) == 0;
}
/// Internal actuator objective. Public velocity-only fitting retains its existing heading law.
struct MotionDriverTarget {
    Vec3 velocity;
    Vec3 forward;
    Vec3 angularVelocity;
    const NavigationAgentProfile* limits{};
    Vec3 observedAcceleration{};
};
struct MotionDriverFit {
    NavigationMotionDriverResult result;
    bool admissible{};
};
[[nodiscard]] MotionDriverFit driveMotionTarget(const INavigationMotionModel& model,
                                                const NavigationMotionDriverSettings& settings,
                                                const NavigationMotionEnvironment& environment,
                                                const NavigationMotionState& state,
                                                NavigationMotionControl previous,
                                                const MotionDriverTarget& target,
                                                float deltaTime);
} // namespace beyond_the_stars::motion_detail
