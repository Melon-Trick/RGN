#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/INav3DPathfinder.h>

namespace beyond_the_stars {
class Nav3DLazyThetaStar final : public INav3DPathfinder {
public:
    [[nodiscard]] PathResult find(const Volume&, Vec3, Vec3, const QueryOptions& = {}) const override;
};
} // namespace beyond_the_stars
