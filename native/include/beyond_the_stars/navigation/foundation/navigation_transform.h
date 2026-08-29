#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

struct NavigationTransform {
    Vec3 translation{};
    Vec3 forward{1.0F, 0.0F, 0.0F};
    Vec3 up{0.0F, 0.0F, 1.0F};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] Vec3 right() const noexcept;
    [[nodiscard]] Vec3 transformVector(Vec3 local) const noexcept;
    [[nodiscard]] Vec3 inverseTransformVector(Vec3 world) const noexcept;
    [[nodiscard]] Vec3 transformPoint(Vec3 local) const noexcept;
    [[nodiscard]] Vec3 inverseTransformPoint(Vec3 world) const noexcept;
    [[nodiscard]] Aabb transformBounds(const Aabb& local) const noexcept;
    [[nodiscard]] NavigationTransform integrated(
        Vec3 linearVelocity, Vec3 angularVelocity,
        float seconds) const noexcept;
};

} // namespace beyond_the_stars
