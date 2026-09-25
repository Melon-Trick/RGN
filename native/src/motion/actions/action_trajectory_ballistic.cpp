#include <beyond_the_stars/motion/actions/action_trajectory_strategies.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cmath>
#include <memory>
#include <optional>
namespace beyond_the_stars::action_detail {
namespace {
class Ballistic final : public NavigationActionTrajectory {
public:
    Vec3 from{}, to{}, launch{}, gravity{};
    float seconds{};
    float duration() const noexcept override {
        return seconds;
    }
    std::optional<MovementState> sample(float time) const override {
        if (!std::isfinite(time) || time < 0 || time > seconds)
            return {};
        MovementState result;
        result.position =
            time == seconds ? to : from + launch * time + gravity * (.5F * time * time);
        result.velocity = launch + gravity * time;
        result.acceleration = gravity;
        return result.valid() ? std::optional{result} : std::nullopt;
    }
};
} // namespace
std::shared_ptr<const NavigationActionTrajectory>
ballistic(Vec3 from, Vec3 to, const NavigationTransitionConstraint& c) {
    auto result = std::make_shared<Ballistic>();
    result->from = from;
    result->to = to;
    result->seconds = c.duration;
    result->gravity = c.gravity;
    result->launch = (to - from - c.gravity * (.5F * c.duration * c.duration)) / c.duration;
    const float speed = result->launch.length();
    const auto end = result->sample(c.duration);
    if (!std::isfinite(speed) || speed < c.minimumSpeed || speed > c.maximumSpeed || !end
        || !directionMatches(result->launch, c.entryDirection, c.directionToleranceRadians)
        || !directionMatches(end->velocity, c.exitDirection, c.directionToleranceRadians))
        return {};
    // Quadratic coordinate extrema catch finite endpoints hiding an overflowing apex.
    for (int axis = 0; axis < 3; ++axis) {
        const float v = axis == 0   ? result->launch.x
                        : axis == 1 ? result->launch.y
                                    : result->launch.z;
        const float g = axis == 0 ? c.gravity.x : axis == 1 ? c.gravity.y : c.gravity.z;
        const float t = g == 0 ? 0 : -v / g;
        if (t > 0 && t < c.duration && !result->sample(t))
            return {};
    }
    return result;
}
} // namespace beyond_the_stars::action_detail
