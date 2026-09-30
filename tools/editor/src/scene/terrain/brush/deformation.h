#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <span>

namespace bts_editor::brush_detail {
/// Displacement borrows immutable preparation and computes a vertical delta from
/// the original vertex. Shared vertices receive the same delta and radial weight.
template <class Displacement>
void deform(std::span<beyond_the_stars::Triangle> triangles,
            beyond_the_stars::Vec3 center,
            float radius,
            const Displacement& displacement) {
    for (auto& triangle : triangles)
        for (auto* point : {&triangle.a, &triangle.b, &triangle.c}) {
            const auto delta = *point - center;
            const float t = std::max(0.F, 1.F - std::hypot(delta.x, delta.y) / radius);
            const float change = displacement(*point);
            point->z += change * t * t * (3.F - 2.F * t);
        }
}
inline float approach(float height, float target, float amount) {
    return (target - height) * std::clamp(amount, 0.F, 1.F);
}
} // namespace bts_editor::brush_detail
