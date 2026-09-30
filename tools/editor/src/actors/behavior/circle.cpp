#include <beyond_the_stars/navigation/foundation/math_constants.h>

#include <cmath>
#include <cstddef>
#include <vector>

#include <bts_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace bts_editor::behavior_detail {
std::vector<Vec3> circle(const Behavior& behavior, Vec3, Vec3) {
    std::vector<Vec3> result;
    result.reserve(static_cast<std::size_t>(behavior.samples));
    for (int i = 1; i <= behavior.samples; ++i) {
        const float angle = beyond_the_stars::math::tau * static_cast<float>(i)
                            / static_cast<float>(behavior.samples)
                            * (behavior.clockwise ? -1.F : 1.F);
        result.push_back(
            behavior.center
            + Vec3{std::cos(angle) * behavior.radius, std::sin(angle) * behavior.radius, 0});
    }
    return result;
}
} // namespace bts_editor::behavior_detail
