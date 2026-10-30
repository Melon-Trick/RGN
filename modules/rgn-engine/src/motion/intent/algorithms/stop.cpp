#include <rgn/motion/intent/steering_algorithms.h>

#include <optional>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn::steering_detail {
std::optional<Vec3> stop(const Context&) noexcept {
    return Vec3{};
}
} // namespace rgn::steering_detail
