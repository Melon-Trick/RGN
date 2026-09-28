#pragma once
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <memory>
#include <string>

namespace bts_editor {
enum class DynamicsKind {
    kinematic,
    vehicle,
    sixDof,
    registered
};
struct ActorDynamics {
    beyond_the_stars::NavigationMotionDriverSettings driver;
    DynamicsKind kind{DynamicsKind::kinematic};
    std::string modelName;
    /// Explicit Studio rail/arc executor with fixed orientation and inelastic landing.
    bool actionMotion{};
    beyond_the_stars::GroundVehicleMotionSettings vehicle;
    beyond_the_stars::SixDofMotionSettings sixDof;
    beyond_the_stars::NavigationMotionEnvironment environment;
    beyond_the_stars::Vec3 forward{1, 0, 0}, up{0, 0, 1};
    [[nodiscard]] bool valid() const;
};
using DynamicsFrame = beyond_the_stars::NavigationMotionDriverResult;
[[nodiscard]] std::shared_ptr<const beyond_the_stars::INavigationMotionModel>
resolveModel(const ActorDynamics& settings,
             const beyond_the_stars::NavigationMotionModelRegistry& registered);
} // namespace bts_editor
