#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/INav3DPathfinder.h>

namespace beyond_the_stars {

class Nav3DVolumePathfinder final : public INav3DPathfinder {
public:
    [[nodiscard]] PathResult find(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}) const override;
};

using Pathfinder = Nav3DVolumePathfinder;

} // namespace beyond_the_stars
