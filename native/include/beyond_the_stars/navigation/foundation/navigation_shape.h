#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

enum class NavigationShapeType {
    sphere,
    capsule,
    orientedBox,
};

struct NavigationShape {
    NavigationShapeType type{NavigationShapeType::sphere};
    float radius{0.5F};
    float halfHeight{};
    Vec3 halfExtents{0.5F, 0.5F, 0.5F};
    Vec3 forward{1.0F, 0.0F, 0.0F};
    Vec3 up{0.0F, 0.0F, 1.0F};

    [[nodiscard]] static NavigationShape sphere(float radiusValue) noexcept;
    [[nodiscard]] static NavigationShape
    capsule(float radiusValue, float halfHeightValue, Vec3 axis = {0.0F, 0.0F, 1.0F}) noexcept;
    [[nodiscard]] static NavigationShape orientedBox(Vec3 halfExtentsValue,
                                                     Vec3 forwardValue = {1.0F, 0.0F, 0.0F},
                                                     Vec3 upValue = {0.0F, 0.0F, 1.0F}) noexcept;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] float boundingRadius() const noexcept;
    [[nodiscard]] float supportRadius(Vec3 direction) const noexcept;
};

} // namespace beyond_the_stars
