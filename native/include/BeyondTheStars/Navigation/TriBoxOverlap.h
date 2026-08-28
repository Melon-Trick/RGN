#pragma once

#include <BeyondTheStars/Navigation/NavigationTypes.h>

namespace beyond_the_stars {

[[nodiscard]] bool intersects(const Triangle& triangle, const Aabb& box) noexcept;

} // namespace beyond_the_stars
