#pragma once
#include <rgn/engine/registry/navigation_motion_model_registry.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_driver.h>

#include <cstddef>
#include <memory>
#include <optional>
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
/// One model-body payload and the facts supplied for that same proposal.
/// Historical copies (timeline/read-set) retain these values, never authority.
/// Publication without a new dynamics payload clears its receipt; a refused
/// publication leaves the previously committed frame unchanged. No receipt is
/// inferred from status/work or recycled as an input to a later model call.
struct DynamicsFrame {
    rgn::NavigationMotionStep motion;
    rgn::NavigationMotionControl control;
    std::size_t modelSteps{};
    std::optional<rgn::NavigationDrivenStepReceipt> receipt{};
};
[[nodiscard]] std::shared_ptr<const rgn::INavigationMotionModel>
resolveModel(const ActorDynamics& settings, const rgn::NavigationMotionModelRegistry& registered);
} // namespace rgn_editor
