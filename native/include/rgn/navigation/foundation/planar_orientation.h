#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

namespace rgn::foundation_detail {
// Evaluate float input coordinates in double without changing the boundary tolerance.
inline double signedAreaXY(Vec3 a, Vec3 b, Vec3 point) noexcept {
    return (static_cast<double>(b.x) - static_cast<double>(a.x))
               * (static_cast<double>(point.y) - static_cast<double>(a.y))
           - (static_cast<double>(b.y) - static_cast<double>(a.y))
                 * (static_cast<double>(point.x) - static_cast<double>(a.x));
}
} // namespace rgn::foundation_detail
