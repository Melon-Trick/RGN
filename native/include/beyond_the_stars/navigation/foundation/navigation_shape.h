#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

/// Collision/clearance primitive represented by NavigationShape.
enum class NavigationShapeType {
    /// Isotropic sphere using NavigationShape::radius.
    sphere,
    /// Capsule using radius, halfHeight and the shape up axis.
    capsule,
    /// Oriented box using halfExtents, forward and up.
    orientedBox,
};

/// Engine-independent convex shape used for agents and avoidance obstacles.
///
/// Factory functions initialize only the fields relevant to their type. Orientation vectors are
/// expected to be finite, normalized and non-collinear. All dimensions are half-dimensions in the
/// caller's world units and must be non-negative.
struct NavigationShape {
    /// Active primitive interpretation.
    NavigationShapeType type{NavigationShapeType::sphere};
    /// Sphere/capsule radius in world units.
    float radius{0.5F};
    /// Capsule cylindrical half-height excluding its hemispherical caps.
    float halfHeight{};
    /// Oriented-box half-size along its local forward/right/up axes.
    Vec3 halfExtents{0.5F, 0.5F, 0.5F};
    /// Local forward axis for oriented shapes.
    Vec3 forward{1.0F, 0.0F, 0.0F};
    /// Local up/capsule axis for oriented shapes.
    Vec3 up{0.0F, 0.0F, 1.0F};

    /// Constructs a spherical shape.
    [[nodiscard]] static NavigationShape sphere(float radiusValue) noexcept;
    /// Constructs a capsule whose cylindrical section extends halfHeightValue along @p axis.
    [[nodiscard]] static NavigationShape
    capsule(float radiusValue, float halfHeightValue, Vec3 axis = {0.0F, 0.0F, 1.0F}) noexcept;
    /// Constructs an oriented box from half-extents and an orthonormal orientation basis.
    [[nodiscard]] static NavigationShape orientedBox(Vec3 halfExtentsValue,
                                                     Vec3 forwardValue = {1.0F, 0.0F, 0.0F},
                                                     Vec3 upValue = {0.0F, 0.0F, 1.0F}) noexcept;

    /// Validates finite dimensions, non-negative sizes and a usable orientation basis.
    [[nodiscard]] bool valid() const noexcept;
    /// Returns the radius of a sphere enclosing the entire shape.
    [[nodiscard]] float boundingRadius() const noexcept;
    /// Returns the distance from the center to the supporting plane facing @p direction.
    /// @return Zero for an invalid or degenerate direction.
    [[nodiscard]] float supportRadius(Vec3 direction) const noexcept;
};

} // namespace beyond_the_stars
