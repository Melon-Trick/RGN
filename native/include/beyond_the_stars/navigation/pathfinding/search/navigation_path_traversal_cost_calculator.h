#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

/// Thread-safe extension point assigning non-negative cost to a search edge.
class NavigationPathTraversalCostCalculator {
public:
    NavigationPathTraversalCostCalculator() = default;
    NavigationPathTraversalCostCalculator(const NavigationPathTraversalCostCalculator&) = default;
    NavigationPathTraversalCostCalculator&
    operator=(const NavigationPathTraversalCostCalculator&) = default;
    NavigationPathTraversalCostCalculator(NavigationPathTraversalCostCalculator&&) = default;
    NavigationPathTraversalCostCalculator&
    operator=(NavigationPathTraversalCostCalculator&&) = default;
    virtual ~NavigationPathTraversalCostCalculator() = default;
    /// Returns the base cost of traversing from @p from to adjacent @p to.
    [[nodiscard]] virtual float cost(const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
};

/// Edge cost equal to world-space Euclidean distance.
class NavigationEuclideanTraversalCost final : public NavigationPathTraversalCostCalculator {
public:
    [[nodiscard]] float cost(const Volume& volume, Int3 from, Int3 to) const noexcept override;
};

} // namespace beyond_the_stars
