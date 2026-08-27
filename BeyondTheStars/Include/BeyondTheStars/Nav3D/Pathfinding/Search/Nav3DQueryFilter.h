#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathingTypes.h>

namespace beyond_the_stars {

class Nav3DQueryFilter {
public:
    virtual ~Nav3DQueryFilter() = default;
    [[nodiscard]] virtual bool allow(
        const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
};

class Nav3DAllowAllQueryFilter final : public Nav3DQueryFilter {
public:
    [[nodiscard]] bool allow(
        const Volume&, Int3, Int3) const noexcept override { return true; }
};

} // namespace beyond_the_stars
