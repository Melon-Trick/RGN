#pragma once

#include <BeyondTheStars/Nav3D/Raycasting/Nav3DRaycaster.h>

namespace beyond_the_stars {

struct Nav3DRaycasterTestResult {
    Vec3 start{};
    Vec3 end{};
    float radius{};
    RaycastHit hit{};
    bool reachedEnd{};
};

class Nav3DRaycasterTest final {
public:
    [[nodiscard]] static Nav3DRaycasterTestResult run(
        const Volume& volume, Vec3 start, Vec3 end, float radius = 0.0F);
};

} // namespace beyond_the_stars
