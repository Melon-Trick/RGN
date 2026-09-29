#pragma once
#include <beyond_the_stars/motion/control/movement_controller.h>

#include <algorithm>
#include <optional>

namespace beyond_the_stars::moving_formation_detail {
/// Shared swept-sphere predicate for the prepared and observed common tick.
inline bool separated(Vec3 a, Vec3 b, Vec3 nextA, Vec3 nextB, float radiusA, float radiusB) {
    const auto from = a - b;
    const auto delta = (nextA - a) - (nextB - b);
    const double squared = static_cast<double>(delta.lengthSquared());
    const double phase =
        squared > 0 ? std::clamp(-static_cast<double>(dot(from, delta)) / squared, 0., 1.) : 0.;
    const auto closest = from + delta * static_cast<float>(phase);
    const double radius = static_cast<double>(radiusA) + static_cast<double>(radiusB);
    return static_cast<double>(closest.lengthSquared()) > radius * radius;
}
/// Exact finite-step limits shared by preparation and live execution. Orientation and support
/// are deliberately preserved: a rotating slot frame is not a physical body's facing model.
inline std::optional<MovementState> physicalStep(const NavigationAgentProfile& profile,
                                                 const MovementState& observed,
                                                 Vec3 position,
                                                 float timeStep) {
    auto next = observed;
    next.position = position;
    next.velocity = (position - observed.position) / timeStep;
    next.acceleration = (next.velocity - observed.velocity) / timeStep;
    const auto jerk = (next.acceleration - observed.acceleration) / timeStep;
    const float limit = dot(next.velocity - observed.velocity, observed.velocity) < 0
                            ? profile.maximumDeceleration
                            : profile.maximumAcceleration;
    if (!next.valid() || !jerk.finite() || next.velocity.length() > profile.maximumSpeed
        || next.acceleration.length() > limit || jerk.length() > profile.maximumJerk)
        return std::nullopt;
    return next;
}
} // namespace beyond_the_stars::moving_formation_detail
