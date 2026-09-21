#pragma once
#include <beyond_the_stars/planning/semantic/navigation_semantic.h>

#include <utility>

namespace beyond_the_stars {
/// Fluent value configuration without a terminal build call.
class SemanticPolicySetup final {
public:
    SemanticPolicySetup& allowedSemanticsMask(std::uint32_t value) {
        value_.allowedSemanticsMask = value;
        return *this;
    }
    SemanticPolicySetup& allowBlockedAreas(bool value) {
        value_.allowBlockedAreas = value;
        return *this;
    }
    [[nodiscard]] NavigationSemanticPolicySettings settings() const {
        return value_;
    }

private:
    NavigationSemanticPolicySettings value_;
};
template <class Configure>
[[nodiscard]] NavigationSemanticPolicySettings semanticPolicySettings(Configure&& configure) {
    SemanticPolicySetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
/// Native metadata/region value setup; identity zero requests insertion in the C/Java store.
class SemanticAreaSetup final {
public:
    explicit SemanticAreaSetup(Aabb bounds) {
        value_.bounds = bounds;
    }
    SemanticAreaSetup& id(NavAreaId value) {
        value_.id = value;
        return *this;
    }
    SemanticAreaSetup& bounds(Aabb value) {
        value_.bounds = value;
        return *this;
    }
    SemanticAreaSetup& semantic(NavSemantic value) {
        value_.metadata.semantic = value;
        return *this;
    }
    SemanticAreaSetup& action(NavAction value) {
        value_.metadata.action = value;
        return *this;
    }
    SemanticAreaSetup& traversalCostMultiplier(float value) {
        value_.metadata.traversalCostMultiplier = value;
        return *this;
    }
    SemanticAreaSetup& priority(std::int32_t value) {
        value_.metadata.priority = value;
        return *this;
    }
    SemanticAreaSetup& blocked(bool value) {
        value_.metadata.blocked = value;
        return *this;
    }
    SemanticAreaSetup& userData(std::uint64_t value) {
        value_.metadata.userData = value;
        return *this;
    }
    [[nodiscard]] NavAreaMatch area() const {
        return value_;
    }

private:
    NavAreaMatch value_;
};
template <class Configure>
[[nodiscard]] NavAreaMatch semanticArea(Aabb bounds, Configure&& configure) {
    SemanticAreaSetup setup(bounds);
    std::forward<Configure>(configure)(setup);
    return setup.area();
}
} // namespace beyond_the_stars
