#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/INavigationPathfinder.h>

namespace beyond_the_stars {
class NavigationLazyThetaStar final : public INavigationPathfinder {
public:
    [[nodiscard]] PathResult find(const Volume&, Vec3, Vec3, const QueryOptions& = {}) const override;
};
} // namespace beyond_the_stars
