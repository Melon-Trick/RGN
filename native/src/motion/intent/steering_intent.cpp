#include <beyond_the_stars/motion/intent/steering_intent.h>

#include <algorithm>
#include <cmath>
#include <optional>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace beyond_the_stars {
namespace {
bool nonnegative(float value) {
    return std::isfinite(value) && value >= 0;
}
Vec3 bounded(Vec3 value, float maximum) {
    const float length = value.length();
    return length > maximum ? value * (maximum / length) : value;
}
Vec3 approach(Vec3 offset, float maximum, float stop, float slow) {
    const float distance = offset.length();
    if (distance <= stop)
        return {};
    const float speed = maximum * std::clamp((distance - stop) / (slow - stop), 0.F, 1.F);
    return offset * (speed / distance);
}
Vec3 escape(Vec3 away, const SteeringObservation& o, const SteeringIntentSettings& s) {
    const float distance = away.length();
    if (distance >= s.safeDistance)
        return {};
    // Coincident observations have no geometric direction: use the agent's explicit heading.
    const Vec3 direction = distance > 0 ? away / distance : o.forward.normalized(0);
    const float brake = std::clamp((s.safeDistance - distance) / s.slowingDistance, 0.F, 1.F);
    return direction * (s.maximumSpeed * brake);
}
} // namespace
bool SteeringObservation::valid() const noexcept {
    return position.finite() && velocity.finite() && std::isfinite(velocity.lengthSquared())
           && forward.finite() && std::isfinite(forward.lengthSquared())
           && forward.lengthSquared() > 0;
}
bool SteeringIntentSettings::valid() const noexcept {
    return mode <= SteeringMode::matchVelocity && target.finite() && targetVelocity.finite()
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
    Vec3 offset = s.target - o.position;
    if (!offset.finite() || !std::isfinite(offset.lengthSquared()))
        return {};
    if (s.mode == SteeringMode::pursue || s.mode == SteeringMode::evade) {
        const float speed = std::max(s.maximumSpeed, o.velocity.length());
        const float time = speed > 0 ? std::min(s.predictionSeconds, offset.length() / speed) : 0;
        offset += s.targetVelocity * time;
        if (!offset.finite() || !std::isfinite(offset.lengthSquared()))
            return {};
    }
    Vec3 result;
    switch (s.mode) {
        case SteeringMode::stop:
            break;
        case SteeringMode::seek:
            result = offset.normalized(0) * s.maximumSpeed;
            break;
        case SteeringMode::arrive:
        case SteeringMode::pursue:
            result = approach(offset, s.maximumSpeed, s.stoppingDistance, s.slowingDistance);
            break;
        case SteeringMode::flee:
        case SteeringMode::evade:
            result = escape(-offset, o, s);
            break;
        case SteeringMode::matchVelocity:
            result = bounded(s.targetVelocity, s.maximumSpeed);
            break;
        case SteeringMode::orbit: {
            const auto up = s.up.normalized(0);
            Vec3 radial = -offset - up * dot(-offset, up);
            const float radius = radial.length();
            if (radius == 0) {
                radial = o.forward - up * dot(o.forward, up);
                if (radial.lengthSquared() == 0)
                    radial = cross(up, std::abs(up.x) < .9F ? Vec3{1, 0, 0} : Vec3{0, 1, 0});
            }
            radial = radial.normalized(0);
            const auto tangent = cross(up, radial) * (s.clockwise ? -1.F : 1.F);
            result = tangent * s.maximumSpeed + s.targetVelocity
                     + radial * ((s.orbitRadius - radius) / s.responseSeconds)
                     + up * (dot(offset, up) / s.responseSeconds);
            if (!result.finite() || !std::isfinite(result.lengthSquared()))
                return {};
            result = bounded(result, s.maximumSpeed);
            break;
        }
    }
    if (!result.finite() || !std::isfinite(result.lengthSquared()))
        return {};
    return result;
}
} // namespace beyond_the_stars
