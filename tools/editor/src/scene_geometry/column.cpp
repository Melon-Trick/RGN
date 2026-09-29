#include <beyond_the_stars/navigation/foundation/math_constants.h>

#include <cmath>

#include "generator.h"

namespace bts_editor::scene_geometry {
using beyond_the_stars::math::tau;
Geometry column(int segments) {
    Geometry result;
    for (int i = 0; i < segments; ++i) {
        const float a = tau * static_cast<float>(i) / static_cast<float>(segments);
        const float b = tau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const Vec3 p{.5F * std::cos(a), .5F * std::sin(a), 0},
            q{.5F * std::cos(b), .5F * std::sin(b), 0}, up{0, 0, 1};
        result.push_back({p, q, q + up});
        result.push_back({p, q + up, p + up});
        result.push_back({{}, q, p});
        result.push_back({up, p + up, q + up});
    }
    return result;
}
} // namespace bts_editor::scene_geometry
