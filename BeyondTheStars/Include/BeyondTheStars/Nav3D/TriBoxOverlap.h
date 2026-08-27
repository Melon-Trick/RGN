#pragma once

#include <BeyondTheStars/Nav3D/Nav3DTypes.h>

namespace beyond_the_stars {

[[nodiscard]] bool intersects(const Triangle& triangle, const Aabb& box) noexcept;

} // namespace beyond_the_stars
