#include <beyond_the_stars/motion/intent/steering_algorithms.h>

#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars::steering_detail {
std::optional<Vec3> matchVelocity(const Context& c) noexcept {
    return bounded(c.settings.targetVelocity, c.settings.maximumSpeed);
}
} // namespace beyond_the_stars::steering_detail
