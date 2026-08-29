#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

class NavigationPathHeuristicCalculator {
public:
    virtual ~NavigationPathHeuristicCalculator() = default;
    [[nodiscard]] virtual float estimate(Int3 from, Int3 to, float voxelSize) const noexcept = 0;
};

class NavigationEuclideanHeuristic final : public NavigationPathHeuristicCalculator {
public:
    [[nodiscard]] float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override;
};

class NavigationManhattanHeuristic final : public NavigationPathHeuristicCalculator {
public:
    [[nodiscard]] float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override;
};

} // namespace beyond_the_stars
