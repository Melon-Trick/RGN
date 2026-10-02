#include <rgn/motion/intent/steering_algorithms.h>

#include <optional>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn::steering_detail {
std::optional<Vec3> matchVelocity(const Context& c) noexcept {
    return bounded(c.settings.targetVelocity, c.settings.maximumSpeed);
}
} // namespace rgn::steering_detail
