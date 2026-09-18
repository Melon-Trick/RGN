#pragma once
#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>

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
    DynamicsKind kind{DynamicsKind::kinematic};
    std::string modelName;
    beyond_the_stars::GroundVehicleMotionSettings vehicle;
    beyond_the_stars::SixDofMotionSettings sixDof;
    beyond_the_stars::NavigationMotionEnvironment environment;
    beyond_the_stars::Vec3 forward{1, 0, 0}, up{0, 0, 1};
    float horizon{.25F};
    int predictionSteps{4}, sweeps{2};
    [[nodiscard]] bool valid() const;
};
struct DynamicsFrame {
    beyond_the_stars::NavigationMotionStep motion;
    beyond_the_stars::NavigationMotionControl control;
    std::size_t modelSteps{};
};
// Host-side actuator fitting. Every candidate and final pose comes from the native model.
// Stateless model calls are bounded; this is not a contact solver or a feasibility certificate.
[[nodiscard]] DynamicsFrame driveModel(const beyond_the_stars::INavigationMotionModel& model,
                                       const ActorDynamics& settings,
                                       const beyond_the_stars::NavigationMotionState& state,
                                       beyond_the_stars::NavigationMotionControl previous,
                                       beyond_the_stars::Vec3 desiredVelocity,
                                       float deltaTime);
[[nodiscard]] std::shared_ptr<const beyond_the_stars::INavigationMotionModel>
resolveModel(const ActorDynamics& settings,
             const beyond_the_stars::NavigationMotionModelRegistry& registered);
} // namespace bts_editor
