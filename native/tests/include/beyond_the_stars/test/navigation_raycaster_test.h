#pragma once

#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>

namespace beyond_the_stars {

struct NavigationRaycasterTestResult {
    Vec3 start{};
    Vec3 end{};
    float radius{};
    RaycastHit hit{};
    bool reachedEnd{};
};

class NavigationRaycasterTest final {
public:
    [[nodiscard]] static NavigationRaycasterTestResult run(
        const Volume& volume, Vec3 start, Vec3 end, float radius = 0.0F);
};

} // namespace beyond_the_stars
