#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/INavigationPathfinder.h>

namespace beyond_the_stars {

class NavigationVolumePathfinder final : public INavigationPathfinder {
public:
    [[nodiscard]] PathResult find(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}) const override;
};

using Pathfinder = NavigationVolumePathfinder;

} // namespace beyond_the_stars
