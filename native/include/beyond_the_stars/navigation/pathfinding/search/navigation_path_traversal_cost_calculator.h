#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

class NavigationPathTraversalCostCalculator {
public:
    virtual ~NavigationPathTraversalCostCalculator() = default;
    [[nodiscard]] virtual float cost(
        const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
};

class NavigationEuclideanTraversalCost final : public NavigationPathTraversalCostCalculator {
public:
    [[nodiscard]] float cost(
        const Volume& volume, Int3 from, Int3 to) const noexcept override;
};

} // namespace beyond_the_stars
