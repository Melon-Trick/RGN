#include <beyond_the_stars/motion/intent/steering_algorithms.h>

#include <algorithm>
#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars::steering_detail {
std::optional<Vec3> arrive(const Context& c) noexcept {
    const auto& s = c.settings;
    const float distance = c.offset.length();
    if (distance <= s.stoppingDistance)
        return Vec3{};
    const float speed =
        s.maximumSpeed
        * std::clamp(
            (distance - s.stoppingDistance) / (s.slowingDistance - s.stoppingDistance), 0.F, 1.F);
    return c.offset * (speed / distance);
}
} // namespace beyond_the_stars::steering_detail
