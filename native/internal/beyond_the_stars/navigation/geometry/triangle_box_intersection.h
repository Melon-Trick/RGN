#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars::geometry_detail {

[[nodiscard]] bool intersects(
    const Triangle& triangle, const Aabb& box) noexcept;

} // namespace beyond_the_stars::geometry_detail
