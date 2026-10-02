#pragma once
#include <rgn/navigation/foundation/navigation_types.h>

namespace rgn::geometry_detail {
/// Widen each coordinate before multiplication and accumulation.
constexpr double dotWide(Vec3 a, Vec3 b) noexcept {
    return static_cast<double>(a.x) * static_cast<double>(b.x)
           + static_cast<double>(a.y) * static_cast<double>(b.y)
           + static_cast<double>(a.z) * static_cast<double>(b.z);
}
} // namespace rgn::geometry_detail
