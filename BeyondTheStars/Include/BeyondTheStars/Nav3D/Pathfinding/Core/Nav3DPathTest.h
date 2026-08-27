#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathLibrary.h>

namespace beyond_the_stars {

struct Nav3DPathTestResult {
    PathResult query;
    bool reachedTarget{};
    float endpointError{};
};

class Nav3DPathTest final {
public:
    [[nodiscard]] static Nav3DPathTestResult run(
        const Volume& volume, Vec3 start, Vec3 target,
        const QueryOptions& options = {}, float endpointTolerance = 1.0e-4F);
};

} // namespace beyond_the_stars
