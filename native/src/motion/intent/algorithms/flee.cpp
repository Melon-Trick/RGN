#include <rgn/motion/intent/steering_algorithms.h>

#include <algorithm>
#include <optional>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn::steering_detail {
std::optional<Vec3> flee(const Context& c) noexcept {
    const auto& s = c.settings;
    const auto away = -c.offset;
    const float distance = away.length();
    if (distance >= s.safeDistance)
        return Vec3{};
    // Coincident observations use the host's heading, never an arbitrary random direction.
    const Vec3 direction = distance > 0 ? away / distance : c.observation.forward.normalized(0);
    const float brake = std::clamp((s.safeDistance - distance) / s.slowingDistance, 0.F, 1.F);
    return direction * (s.maximumSpeed * brake);
}
} // namespace rgn::steering_detail
