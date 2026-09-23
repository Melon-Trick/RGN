#include <beyond_the_stars/motion/intent/steering_algorithms.h>

#include <cmath>
#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars::steering_detail {
std::optional<Vec3> orbit(const Context& c) noexcept {
    const auto& s = c.settings;
    const auto up = s.up.normalized(0);
    Vec3 radial = -c.offset - up * dot(-c.offset, up);
    const float radius = radial.length();
    if (radius == 0) {
        radial = c.observation.forward - up * dot(c.observation.forward, up);
        if (radial.lengthSquared() == 0)
            radial = cross(up, std::abs(up.x) < .9F ? Vec3{1, 0, 0} : Vec3{0, 1, 0});
    }
    radial = radial.normalized(0);
    const auto tangent = cross(up, radial) * (s.clockwise ? -1.F : 1.F);
    const auto result = tangent * s.maximumSpeed + s.targetVelocity
                        + radial * ((s.orbitRadius - radius) / s.responseSeconds)
                        + up * (dot(c.offset, up) / s.responseSeconds);
    if (!result.finite() || !std::isfinite(result.lengthSquared()))
        return {};
    return bounded(result, s.maximumSpeed);
}
} // namespace beyond_the_stars::steering_detail
