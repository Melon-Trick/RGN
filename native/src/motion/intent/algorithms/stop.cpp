#include <beyond_the_stars/motion/intent/steering_algorithms.h>

#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars::steering_detail {
std::optional<Vec3> stop(const Context&) noexcept {
    return Vec3{};
}
} // namespace beyond_the_stars::steering_detail
