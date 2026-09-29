#pragma once
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <algorithm>
#include <cmath>
namespace beyond_the_stars::moving_formation_detail {
/// Conservative leading extent of generated slot centres for a valid rigid frame.
/// maximumOffset is (memberCount-1)*effectiveSpacing; custom layouts are unsupported.
/// Circle has offsets on both forward sides. Other built-in layouts extend backwards.
/// This is anticipation only: Work must still certify actual support, bodies and dynamics.
inline double leadingExtent(NavigationFormationShape shape,
                            const NavigationTransform& frame,
                            Vec3 travel,
                            double maximumOffset) noexcept {
    const double length = std::hypot(double(travel.x), double(travel.y), double(travel.z));
    if (length == 0)
        return 0;
    const auto project = [&](Vec3 axis) {
        return (double(axis.x) * double(travel.x) + double(axis.y) * double(travel.y)
                + double(axis.z) * double(travel.z))
               / length;
    };
    const double forward = project(frame.forward.normalized());
    return maximumOffset
           * ((shape == NavigationFormationShape::circle ? std::abs(forward)
                                                         : std::max(0., -forward))
              + std::abs(project(frame.right())));
}
} // namespace beyond_the_stars::moving_formation_detail
