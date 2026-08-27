#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathingTypes.h>

namespace beyond_the_stars {

class Nav3DPathHeuristicCalculator {
public:
    virtual ~Nav3DPathHeuristicCalculator() = default;
    [[nodiscard]] virtual float estimate(Int3 from, Int3 to, float voxelSize) const noexcept = 0;
};

class Nav3DEuclideanHeuristic final : public Nav3DPathHeuristicCalculator {
public:
    [[nodiscard]] float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override;
};

class Nav3DManhattanHeuristic final : public Nav3DPathHeuristicCalculator {
public:
    [[nodiscard]] float estimate(Int3 from, Int3 to, float voxelSize) const noexcept override;
};

} // namespace beyond_the_stars
