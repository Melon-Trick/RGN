#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars::geometry_detail {
/// Widen each coordinate before multiplication and accumulation.
constexpr double dotWide(Vec3 a, Vec3 b) noexcept {
    return static_cast<double>(a.x) * static_cast<double>(b.x)
           + static_cast<double>(a.y) * static_cast<double>(b.y)
           + static_cast<double>(a.z) * static_cast<double>(b.z);
}
} // namespace beyond_the_stars::geometry_detail
