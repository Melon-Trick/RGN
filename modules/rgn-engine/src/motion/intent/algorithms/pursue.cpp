#include <rgn/motion/intent/steering_algorithms.h>

#include <optional>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn::steering_detail {
std::optional<Vec3> pursue(const Context& c) noexcept {
    const auto prediction = predicted(c);
    return prediction ? arrive(*prediction) : std::nullopt;
}
} // namespace rgn::steering_detail
