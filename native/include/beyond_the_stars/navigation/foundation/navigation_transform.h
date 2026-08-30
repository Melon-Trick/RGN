#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

/// Rigid navigation frame represented by translation plus orthonormal forward/up axes.
///
/// The right axis is derived, so scale and shear are intentionally unsupported. This keeps moving
/// reference-frame transforms deterministic and directly usable by navigation/physics adapters.
struct NavigationTransform {
    /// World-space origin of the local frame.
    Vec3 translation{};
    /// World-space local forward axis.
    Vec3 forward{1.0F, 0.0F, 0.0F};
    /// World-space local up axis.
    Vec3 up{0.0F, 0.0F, 1.0F};

    /// Validates finite translation and a normalized, non-collinear orientation basis.
    [[nodiscard]] bool valid() const noexcept;
    /// Returns the derived local right axis in world space.
    [[nodiscard]] Vec3 right() const noexcept;
    /// Rotates a local vector into world space without applying translation.
    [[nodiscard]] Vec3 transformVector(Vec3 local) const noexcept;
    /// Rotates a world vector into local space without applying translation.
    [[nodiscard]] Vec3 inverseTransformVector(Vec3 world) const noexcept;
    /// Transforms a local point into world space.
    [[nodiscard]] Vec3 transformPoint(Vec3 local) const noexcept;
    /// Transforms a world point into local space.
    [[nodiscard]] Vec3 inverseTransformPoint(Vec3 world) const noexcept;
    /// Returns the world-axis-aligned bounds enclosing transformed local bounds.
    [[nodiscard]] Aabb transformBounds(const Aabb& local) const noexcept;
    /// Integrates constant linear/angular velocity over @p seconds and re-orthonormalizes axes.
    [[nodiscard]] NavigationTransform
    integrated(Vec3 linearVelocity, Vec3 angularVelocity, float seconds) const noexcept;

    /// Compares the complete rigid-frame representation exactly.
    constexpr bool operator==(const NavigationTransform&) const noexcept = default;
};

} // namespace beyond_the_stars
