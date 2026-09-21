#pragma once
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>

#include <functional>
namespace beyond_the_stars {
/// Fluent configuration of semantic zones; adding to a store assigns the identity.
class ModifierSetup final {
public:
    explicit ModifierSetup(Aabb bounds) {
        value_.bounds = bounds;
    }
    ModifierSetup& id(NavigationModifierId value) {
        value_.id = value;
        return *this;
    }
    ModifierSetup& bounds(Aabb value) {
        value_.bounds = value;
        return *this;
    }
    ModifierSetup& costMultiplier(float value) {
        value_.costMultiplier = value;
        return *this;
    }
    ModifierSetup& usageFlags(NavigationUsageFlags value) {
        value_.usageFlags = value;
        return *this;
    }
    ModifierSetup& enabled(bool value) {
        value_.enabled = value;
        return *this;
    }
    [[nodiscard]] NavigationModifierVolume settings() const {
        return value_;
    }

private:
    NavigationModifierVolume value_{};
};
class UsageSetup final {
public:
    UsageSetup& allowed(NavigationUsageFlags value) {
        value_.allowed = value;
        return *this;
    }
    UsageSetup& required(NavigationUsageFlags value) {
        value_.required = value;
        return *this;
    }
    UsageSetup& blocked(NavigationUsageFlags value) {
        value_.blocked = value;
        return *this;
    }
    [[nodiscard]] NavigationUsagePolicy settings() const {
        return value_;
    }

private:
    NavigationUsagePolicy value_{};
};
[[nodiscard]] inline NavigationModifierVolume
modifierVolume(Aabb bounds, const std::function<void(ModifierSetup&)>& configure = {}) {
    ModifierSetup setup(bounds);
    if (configure)
        configure(setup);
    return setup.settings();
}
[[nodiscard]] inline NavigationUsagePolicy
usagePolicy(const std::function<void(UsageSetup&)>& configure = {}) {
    UsageSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
