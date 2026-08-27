#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathingTypes.h>

namespace beyond_the_stars {

class INav3DPathfinder {
public:
    virtual ~INav3DPathfinder() = default;
    [[nodiscard]] virtual PathResult find(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}) const = 0;
};

} // namespace beyond_the_stars
