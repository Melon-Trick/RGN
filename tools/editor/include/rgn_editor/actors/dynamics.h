#pragma once
#include <rgn/engine/registry/navigation_motion_model_registry.h>
#include <rgn/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <memory>
#include <string>

namespace rgn_editor {
enum class DynamicsKind {
    kinematic,
    vehicle,
    sixDof,
    registered
};
struct ActorDynamics {
    rgn::NavigationMotionDriverSettings driver;
    DynamicsKind kind{DynamicsKind::kinematic};
    std::string modelName;
    /// Explicit Studio rail/arc executor with fixed orientation and inelastic landing.
    bool actionMotion{};
    rgn::GroundVehicleMotionSettings vehicle;
    rgn::SixDofMotionSettings sixDof;
    rgn::NavigationMotionEnvironment environment;
    rgn::Vec3 forward{1, 0, 0}, up{0, 0, 1};
    [[nodiscard]] bool valid() const;
};
using DynamicsFrame = rgn::NavigationMotionDriverResult;
[[nodiscard]] std::shared_ptr<const rgn::INavigationMotionModel>
resolveModel(const ActorDynamics& settings, const rgn::NavigationMotionModelRegistry& registered);
} // namespace rgn_editor
