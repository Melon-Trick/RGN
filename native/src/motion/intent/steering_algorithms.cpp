#include <beyond_the_stars/motion/intent/steering_algorithms.h>
#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

#include "beyond_the_stars/motion/intent/steering_intent.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars::steering_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable algorithms{
    std::array{std::pair{SteeringMode::stop, &stop},
               std::pair{SteeringMode::seek, &seek},
               std::pair{SteeringMode::arrive, &arrive},
               std::pair{SteeringMode::flee, &flee},
               std::pair{SteeringMode::pursue, &pursue},
               std::pair{SteeringMode::evade, &evade},
               std::pair{SteeringMode::orbit, &orbit},
               std::pair{SteeringMode::matchVelocity, &matchVelocity}}};
} // namespace
Algorithm algorithm(SteeringMode mode) noexcept {
    const auto* selected = algorithms.find(mode);
    return selected ? *selected : nullptr;
}
Vec3 bounded(Vec3 value, float maximum) noexcept {
    const float length = value.length();
    return length > maximum ? value * (maximum / length) : value;
}
std::optional<Context> predicted(const Context& c) noexcept {
    const float speed = std::max(c.settings.maximumSpeed, c.observation.velocity.length());
    const float time =
        speed > 0 ? std::min(c.settings.predictionSeconds, c.offset.length() / speed) : 0;
    const auto offset = c.offset + c.settings.targetVelocity * time;
    if (!offset.finite() || !std::isfinite(offset.lengthSquared()))
        return {};
    return Context{c.observation, c.settings, offset};
}
} // namespace beyond_the_stars::steering_detail
