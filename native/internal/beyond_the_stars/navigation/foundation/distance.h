#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cmath>

namespace beyond_the_stars::geometry_detail {
/// Widen before subtraction so valid float world positions do not overflow.
inline double distanceDouble(Vec3 a, Vec3 b) noexcept {
    return std::hypot(static_cast<double>(a.x) - static_cast<double>(b.x),
                      static_cast<double>(a.y) - static_cast<double>(b.y),
                      static_cast<double>(a.z) - static_cast<double>(b.z));
}
} // namespace beyond_the_stars::geometry_detail
