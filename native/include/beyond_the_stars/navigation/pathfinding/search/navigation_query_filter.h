#pragma once

#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

namespace beyond_the_stars {

/// Thread-safe edge constraint and cost-multiplier extension point.
class NavigationQueryFilter {
public:
    NavigationQueryFilter() = default;
    NavigationQueryFilter(const NavigationQueryFilter&) = default;
    NavigationQueryFilter& operator=(const NavigationQueryFilter&) = default;
    NavigationQueryFilter(NavigationQueryFilter&&) = default;
    NavigationQueryFilter& operator=(NavigationQueryFilter&&) = default;
    virtual ~NavigationQueryFilter() = default;
    /// Returns whether the directed edge may be traversed.
    [[nodiscard]] virtual bool allow(const Volume& volume, Int3 from, Int3 to) const noexcept = 0;
    [[nodiscard]] virtual float costMultiplier(const Volume&, Int3, Int3) const noexcept {
        return 1.0F;
    }
};

/// Stateless policy accepting every candidate edge.
class NavigationAllowAllQueryFilter final : public NavigationQueryFilter {
public:
    [[nodiscard]] bool allow(const Volume&, Int3, Int3) const noexcept override {
        return true;
    }
};

/// Logical AND and multiplicative composition of multiple immutable filters.
class NavigationCompositeQueryFilter final : public NavigationQueryFilter {
public:
    /// Retains filters in evaluation order; null entries make the composite invalid.
    explicit NavigationCompositeQueryFilter(
        std::vector<std::shared_ptr<const NavigationQueryFilter>> filters);

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool allow(const Volume& volume, Int3 from, Int3 to) const noexcept override;
    [[nodiscard]] float
    costMultiplier(const Volume& volume, Int3 from, Int3 to) const noexcept override;

private:
    std::vector<std::shared_ptr<const NavigationQueryFilter>> filters_;
};

} // namespace beyond_the_stars
