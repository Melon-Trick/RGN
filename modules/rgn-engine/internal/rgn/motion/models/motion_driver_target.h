#pragma once
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <limits>
namespace rgn::motion_detail {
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
// Synchronous candidate-assessment port, distinct from prediction/objective and
// live admission. Composition binds immutable source/geometry/capabilities and
// owns their lifetime, serialization and query quota for this fit. No borrowed
// state, callback or permission may escape. Assess only the immediate source ->
// candidate interval, never pretend a held horizon is a certificate.
// Return a nonnegative violation (positive infinity means refused), exactly zero
// iff this policy permits the candidate. A positive value is a sampled refusal,
// never proof that no feasible control exists. NaN/negative values are contract
// errors; exceptions propagate once, without retry or refunded rollout work.
// Queries are bounded by the search's evaluator-call contract; their own costs
// and resources are not model integration credits. No query applies a body,
// publishes tracking, renews work or asserts future contact/parking capability.
class IMotionDriverConstraint {
public:
    IMotionDriverConstraint() = default;
    IMotionDriverConstraint(const IMotionDriverConstraint&) = default;
    IMotionDriverConstraint& operator=(const IMotionDriverConstraint&) = default;
    IMotionDriverConstraint(IMotionDriverConstraint&&) = default;
    IMotionDriverConstraint& operator=(IMotionDriverConstraint&&) = default;
    virtual ~IMotionDriverConstraint() = default;
    [[nodiscard]] virtual double violation(const NavigationMotionState& source,
                                           const NavigationMotionStep& candidate,
                                           float deltaTime) const = 0;
};
class IMotionDriverRollout;
// Explicit composition adds a constraint to the native target.limits policy;
// it cannot weaken declared dynamics. The additional policy is queried only on
// native-admissible predictions; native refusals keep their own violation/work.
// No unqueried property is certified. Uses the existing constrained search/tie law.
// The original overload composes only target.limits/observedAcceleration and
// keeps the standalone unconstrained law when limits are absent. Neither entry
// certifies source freshness or publishes/applies the selected immediate result.
[[nodiscard]] MotionDriverFit driveMotionTarget(const IMotionDriverRollout& rollout,
                                                const NavigationMotionDriverSettings& settings,
                                                const NavigationMotionEnvironment& environment,
                                                const NavigationMotionState& state,
                                                NavigationMotionControl previous,
                                                const MotionDriverTarget& target,
                                                float deltaTime,
                                                const IMotionDriverConstraint& constraint);
[[nodiscard]] MotionDriverFit driveMotionTarget(const INavigationMotionModel& model,
                                                const NavigationMotionDriverSettings& settings,
                                                const NavigationMotionEnvironment& environment,
                                                const NavigationMotionState& state,
                                                NavigationMotionControl previous,
                                                const MotionDriverTarget& target,
                                                float deltaTime);
} // namespace rgn::motion_detail
