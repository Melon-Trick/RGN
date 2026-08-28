#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathingTypes.h>

namespace beyond_the_stars {

class NavigationQueryFilter {
public:
    virtual ~NavigationQueryFilter() = default;
    [[nodiscard]] virtual bool allow(
        const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
};

class NavigationAllowAllQueryFilter final : public NavigationQueryFilter {
public:
    [[nodiscard]] bool allow(
        const Volume&, Int3, Int3) const noexcept override { return true; }
};

} // namespace beyond_the_stars
