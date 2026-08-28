#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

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
