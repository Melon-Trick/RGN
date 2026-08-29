#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

class NavigationQueryFilter {
public:
    virtual ~NavigationQueryFilter() = default;
    [[nodiscard]] virtual bool allow(
        const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
    [[nodiscard]] virtual float costMultiplier(
        const Volume&, Int3, Int3) const noexcept { return 1.0F; }
};

class NavigationAllowAllQueryFilter final : public NavigationQueryFilter {
public:
    [[nodiscard]] bool allow(
        const Volume&, Int3, Int3) const noexcept override { return true; }
};

class NavigationCompositeQueryFilter final : public NavigationQueryFilter {
public:
    explicit NavigationCompositeQueryFilter(
        std::vector<std::shared_ptr<const NavigationQueryFilter>> filters);

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool allow(
        const Volume& volume, Int3 from, Int3 to) const noexcept override;
    [[nodiscard]] float costMultiplier(
        const Volume& volume, Int3 from, Int3 to) const noexcept override;

private:
    std::vector<std::shared_ptr<const NavigationQueryFilter>> filters_;
};

} // namespace beyond_the_stars
