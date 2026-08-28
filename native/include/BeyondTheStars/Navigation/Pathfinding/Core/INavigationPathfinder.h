#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

namespace beyond_the_stars {

class INavigationPathfinder {
public:
    virtual ~INavigationPathfinder() = default;
    [[nodiscard]] virtual PathResult find(
        const Volume& volume, Vec3 start, Vec3 goal,
        const QueryOptions& options = {}) const = 0;
};

} // namespace beyond_the_stars
