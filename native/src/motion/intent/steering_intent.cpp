#include <beyond_the_stars/motion/intent/steering_algorithms.h>
#include <beyond_the_stars/motion/intent/steering_intent.h>

#include <cmath>
#include <optional>
namespace beyond_the_stars {
namespace {
bool nonnegative(float value) {
    return std::isfinite(value) && value >= 0;
}
} // namespace
bool SteeringObservation::valid() const noexcept {
    return position.finite() && velocity.finite() && std::isfinite(velocity.lengthSquared())
           && forward.finite() && std::isfinite(forward.lengthSquared())
           && forward.lengthSquared() > 0;
}
bool SteeringIntentSettings::valid() const noexcept {
    return steering_detail::algorithm(mode) != nullptr && target.finite() && targetVelocity.finite()
           && std::isfinite(targetVelocity.lengthSquared()) && up.finite()
           && std::isfinite(up.lengthSquared()) && up.lengthSquared() > 0
           && nonnegative(maximumSpeed) && nonnegative(stoppingDistance)
           && std::isfinite(slowingDistance) && slowingDistance > stoppingDistance
           && std::isfinite(safeDistance) && safeDistance > 0 && nonnegative(predictionSeconds)
           && std::isfinite(orbitRadius) && orbitRadius > 0 && std::isfinite(responseSeconds)
           && responseSeconds > 0;
}
std::optional<Vec3> SteeringIntent::evaluate(const SteeringObservation& o,
                                             const SteeringIntentSettings& s) noexcept {
    if (!o.valid() || !s.valid())
        return {};
    const auto offset = s.target - o.position;
    if (!offset.finite() || !std::isfinite(offset.lengthSquared()))
        return {};
    const auto result = steering_detail::algorithm(s.mode)({o, s, offset});
    if (!result || !result->finite() || !std::isfinite(result->lengthSquared()))
        return {};
    return result;
}
} // namespace beyond_the_stars
