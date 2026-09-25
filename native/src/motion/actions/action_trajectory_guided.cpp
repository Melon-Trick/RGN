#include <beyond_the_stars/motion/actions/action_trajectory_strategies.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <vector>
namespace beyond_the_stars::action_detail {
namespace {
class Guided final : public NavigationActionTrajectory {
public:
    std::vector<Vec3> points;
    std::vector<float> distances;
    float seconds{}, speed{};
    float duration() const noexcept override {
        return seconds;
    }
    std::optional<MovementState> sample(float time) const override {
        if (!std::isfinite(time) || time < 0 || time > seconds)
            return {};
        const float traveled = distances.back() * (time / seconds);
        auto i = static_cast<std::size_t>(
            std::upper_bound(distances.begin(), distances.end(), traveled) - distances.begin());
        i = std::min(i, points.size() - 1);
        const Vec3 delta = points[i] - points[i - 1];
        const float length = distances[i] - distances[i - 1];
        MovementState out;
        out.position = time == seconds
                           ? points.back()
                           : points[i - 1] + delta * ((traveled - distances[i - 1]) / length);
        out.velocity = delta * (speed / length);
        return out.valid() ? std::optional{out} : std::nullopt;
    }
};
} // namespace
std::shared_ptr<const NavigationActionTrajectory>
guided(Vec3 from, Vec3 to, const NavigationTransitionConstraint& c) {
    if (c.guidePoints.front() != from || c.guidePoints.back() != to)
        return {};
    auto result = std::make_shared<Guided>();
    result->points.reserve(c.guidePoints.size());
    result->distances.reserve(c.guidePoints.size());
    result->points.push_back(from);
    result->distances.push_back(0);
    for (const auto point : c.guidePoints) {
        if (point == result->points.back())
            continue;
        const float distance = (point - result->points.back()).length();
        const float next = result->distances.back() + distance;
        if (!std::isfinite(next) || next <= result->distances.back())
            return {};
        result->points.push_back(point);
        result->distances.push_back(next);
    }
    if (result->points.size() < 2)
        return {};
    result->seconds = c.duration > 0 ? c.duration : result->distances.back() / c.maximumSpeed;
    result->speed = result->distances.back() / result->seconds;
    if (c.duration == 0 && result->speed > c.maximumSpeed) {
        result->seconds = std::nextafter(result->seconds, std::numeric_limits<float>::infinity());
        result->speed = result->distances.back() / result->seconds;
    }
    if (!std::isfinite(result->seconds) || result->seconds <= 0 || !std::isfinite(result->speed)
        || result->speed < c.minimumSpeed || result->speed > c.maximumSpeed
        || !directionMatches(
            result->points[1] - from, c.entryDirection, c.directionToleranceRadians)
        || !directionMatches(to - result->points[result->points.size() - 2],
                             c.exitDirection,
                             c.directionToleranceRadians))
        return {};
    return result;
}
} // namespace beyond_the_stars::action_detail
