#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

namespace rgn::foundation_detail {
/// Twice the oriented XY triangle area for a, b and point, in squared distance units.
/// Positive/negative denotes the side of the directed edge a-to-b; zero denotes
/// collinearity in the evaluated expression. Z is ignored. Float inputs are
/// promoted before subtraction/multiplication; no epsilon, normalization or
/// boundary-tolerance policy is introduced by this pure, allocation-free helper.
inline double signedAreaXY(Vec3 a, Vec3 b, Vec3 point) noexcept {
    return (static_cast<double>(b.x) - static_cast<double>(a.x))
               * (static_cast<double>(point.y) - static_cast<double>(a.y))
           - (static_cast<double>(b.y) - static_cast<double>(a.y))
                 * (static_cast<double>(point.x) - static_cast<double>(a.x));
}
} // namespace rgn::foundation_detail
