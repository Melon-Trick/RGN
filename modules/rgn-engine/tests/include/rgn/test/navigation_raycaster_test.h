#pragma once

#include <rgn/world/raycasting/navigation_raycaster.h>

namespace rgn {

struct NavigationRaycasterTestResult {
    Vec3 start{};
    Vec3 end{};
    float radius{};
    RaycastHit hit{};
    bool reachedEnd{};
};

class NavigationRaycasterTest final {
public:
    [[nodiscard]] static NavigationRaycasterTestResult
    run(const Volume& volume, Vec3 start, Vec3 end, float radius = 0.0F);
};

} // namespace rgn
