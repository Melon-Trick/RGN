#include <beyond_the_stars/motion/intent/steering_algorithms.h>

#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars::steering_detail {
std::optional<Vec3> pursue(const Context& c) noexcept {
    const auto prediction = predicted(c);
    return prediction ? arrive(*prediction) : std::nullopt;
}
} // namespace beyond_the_stars::steering_detail
