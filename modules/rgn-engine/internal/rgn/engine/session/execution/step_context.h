#pragma once
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>

#include <optional>

namespace rgn {
/// Stack-only context for an admitted synchronous update. Inputs are borrowed;
/// the optional physical result belongs to this update and is published once.
/// Stages must not retain the context beyond the caller's update.
struct NavigationService::Implementation::StepContext {
    // One model-free view of the SAME admitted source. Composition binds these
    // references after its existing validation; all outlive action/movement/
    // finish stages of this synchronous update. No callback, source or view
    // escapes. No ownership, workspace, permission or work credit is acquired.
    struct DrivenInput {
        const motion_detail::IDrivenMovementPreparation& preparation;
        const NavigationDrivenSettings& settings;
        const NavigationDrivenState& observed;
    };
    Implementation& service;
    Agent& target;
    NavigationAgentHandle handle;
    const MovementState& state;
    float deltaTime;
    const DrivenInput* dynamics;
    std::optional<NavigationDrivenMovement> driven;
    /// Borrowed only for this update. The movement owner captures its prepared
    /// segment before completion can clear/replace the controller. finish() drops
    /// the receipt when no applicable physical proposal is returned.
    std::optional<NavigationDrivenStepReceipt>* drivenReceipt{};

    [[nodiscard]] NavigationServiceOutput finish(MovementCommand command = {}) const;
};
} // namespace rgn
