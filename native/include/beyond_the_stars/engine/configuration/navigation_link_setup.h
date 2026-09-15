#pragma once

#include <beyond_the_stars/engine/configuration/navigation_link_physics.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <cstdint>
#include <functional>
#include <utility>

namespace beyond_the_stars {
/// Configures one connection before any engine mutation. Collision is borrowed only for connect().
class NavigationLinkSetup final {
public:
    NavigationLinkSetup& at(Vec3 entry, Vec3 exit) {
        value_.entry = entry;
        value_.exit = exit;
        endpoints_ = true;
        return *this;
    }
    NavigationLinkSetup& action(NavAction value) {
        value_.action = value;
        return *this;
    }
    NavigationLinkSetup& traversalCost(float value) {
        value_.traversalCost = value;
        return *this;
    }
    NavigationLinkSetup& bidirectional(bool value) {
        value_.bidirectional = value;
        return *this;
    }
    NavigationLinkSetup& enabled(bool value) {
        value_.enabled = value;
        return *this;
    }
    NavigationLinkSetup& userData(std::uint64_t value) {
        value_.userData = value;
        return *this;
    }
    NavigationLinkSetup& constraint(NavigationTransitionConstraint value) {
        value_.constraint = std::move(value);
        return *this;
    }
    NavigationLinkSetup& physics(const std::function<void(NavigationLinkPhysics&)>& configure) {
        NavigationLinkPhysics setup;
        setup.settings(value_.constraint);
        configure(setup);
        value_.constraint = std::move(setup.value_);
        return *this;
    }
    /// Requests the existing native whole-rail certification; supported for guided links only.
    NavigationLinkSetup& collision(const TrajectoryConstraint& snapshot, float radius) {
        collision_ = &snapshot;
        radius_ = radius;
        return *this;
    }
    NavigationLinkSetup& collision(const TrajectoryConstraint&&, float) = delete;

private:
    friend class NavigationEngine;
    NavigationConnection value_;
    const TrajectoryConstraint* collision_{};
    float radius_{};
    bool endpoints_{};
};
} // namespace beyond_the_stars
