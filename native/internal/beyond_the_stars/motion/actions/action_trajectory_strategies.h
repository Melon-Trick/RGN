#pragma once
#include <beyond_the_stars/motion/actions/navigation_action_trajectory.h>
namespace beyond_the_stars::action_detail {
[[nodiscard]] bool directionMatches(Vec3 actual, Vec3 expected, float tolerance);
[[nodiscard]] std::shared_ptr<const NavigationActionTrajectory>
ballistic(Vec3 from, Vec3 to, const NavigationTransitionConstraint& constraint);
[[nodiscard]] std::shared_ptr<const NavigationActionTrajectory>
guided(Vec3 from, Vec3 to, const NavigationTransitionConstraint& constraint);
} // namespace beyond_the_stars::action_detail
