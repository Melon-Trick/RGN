#pragma once

#include <beyond_the_stars/motion/avoidance/reciprocal/vector3.h>

#include <beyond_the_stars/motion/constraints/separation_rounding.h>

namespace beyond_the_stars::avoidance_detail {
/// World-coordinate roundoff reserve shared by constraint construction and swept-body audit.
/// A tangent solution must already leave this reserve; adding it only during the audit would
/// reject a velocity that satisfied every constraint used to select it.
inline float separationRoundingMargin(const Vector3& first, const Vector3& second) noexcept {
    return motion_detail::separationRoundingMargin(abs(first), abs(second));
}
} // namespace beyond_the_stars::avoidance_detail
