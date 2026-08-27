#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathingTypes.h>

namespace beyond_the_stars {

class Nav3DPathTraversalCostCalculator {
public:
    virtual ~Nav3DPathTraversalCostCalculator() = default;
    [[nodiscard]] virtual float cost(
        const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
};

class Nav3DEuclideanTraversalCost final : public Nav3DPathTraversalCostCalculator {
public:
    [[nodiscard]] float cost(
        const Volume& volume, Int3 from, Int3 to) const noexcept override;
};

} // namespace beyond_the_stars
