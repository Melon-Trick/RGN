#include <rgn/motion/intent/steering_algorithms.h>

#include <optional>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn::steering_detail {
std::optional<Vec3> seek(const Context& c) noexcept {
    return c.offset.normalized(0) * c.settings.maximumSpeed;
}
} // namespace rgn::steering_detail
