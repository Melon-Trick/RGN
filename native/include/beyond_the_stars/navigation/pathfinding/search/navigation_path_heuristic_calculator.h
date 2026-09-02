#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

/// Thread-safe extension point estimating remaining search cost.
class NavigationPathHeuristicCalculator {
public:
    NavigationPathHeuristicCalculator() = default;
    NavigationPathHeuristicCalculator(const NavigationPathHeuristicCalculator&) = default;
    NavigationPathHeuristicCalculator&
    operator=(const NavigationPathHeuristicCalculator&) = default;
    NavigationPathHeuristicCalculator(NavigationPathHeuristicCalculator&&) = default;
    NavigationPathHeuristicCalculator& operator=(NavigationPathHeuristicCalculator&&) = default;
    virtual ~NavigationPathHeuristicCalculator() = default;
    /// Returns a finite, non-negative estimate from @p from to @p to.
    [[nodiscard]] virtual float estimate(Int3 from, Int3 to, float voxelSize) const noexcept = 0;
};

/// Admissible straight-line heuristic for isotropic voxel movement.
class NavigationEuclideanHeuristic final : public NavigationPathHeuristicCalculator {
public:
    [[nodiscard]] float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override;
};

/// Axis-distance heuristic for movement restricted to cardinal voxel edges.
class NavigationManhattanHeuristic final : public NavigationPathHeuristicCalculator {
public:
    [[nodiscard]] float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override;
};

} // namespace beyond_the_stars
