#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

namespace rgn::geometry_detail {

[[nodiscard]] bool intersects(const Triangle& triangle, const Aabb& box) noexcept;

} // namespace rgn::geometry_detail
