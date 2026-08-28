#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/INavigationPathfinder.h>

namespace beyond_the_stars {

class NavigationKinematicAStar final : public INavigationPathfinder {
public:
    [[nodiscard]] PathResult find(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}) const override;
};

} // namespace beyond_the_stars
