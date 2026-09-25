#include <beyond_the_stars/motion/actions/action_trajectory_strategies.h>
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_link_physics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
namespace beyond_the_stars {
bool action_detail::directionMatches(Vec3 actual, Vec3 expected, float tolerance) {
    return expected == Vec3{}
           || (actual != Vec3{}
               && dot(actual.normalized(), expected.normalized()) >= std::cos(tolerance) - 1e-6F);
}
std::shared_ptr<const NavigationActionTrajectory>
makeActionTrajectory(Vec3 from,
                     Vec3 to,
                     const NavigationTransitionConstraint& constraint,
                     std::size_t maximumGuidePoints) {
    if (!from.finite() || !to.finite() || constraint.guidePoints.size() > maximumGuidePoints
        || !constraint.valid())
        return {};
    using Factory = std::shared_ptr<const NavigationActionTrajectory> (*)(
        Vec3, Vec3, const NavigationTransitionConstraint&);
    struct Strategy {
        NavigationTransitionMotion motion;
        Factory factory;
    };
    static constexpr std::array strategies{
        Strategy{NavigationTransitionMotion::ballistic, action_detail::ballistic},
        Strategy{NavigationTransitionMotion::guided, action_detail::guided}};
    const auto selected = std::ranges::find(strategies, constraint.motion, &Strategy::motion);
    return selected == strategies.end() ? nullptr : selected->factory(from, to, constraint);
}
std::shared_ptr<const NavigationActionTrajectory>
makeActionTrajectory(Vec3 from,
                     Vec3 to,
                     std::size_t maximumGuidePoints,
                     const std::function<void(NavigationLinkPhysics&)>& configure) {
    if (!configure)
        return {};
    NavigationLinkPhysics settings;
    configure(settings);
    return makeActionTrajectory(from, to, settings.value_, maximumGuidePoints);
}
} // namespace beyond_the_stars
