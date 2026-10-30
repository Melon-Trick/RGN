#pragma once
#include <rgn/engine/session/execution/driven_step_access.h>
#include <rgn/engine/session/navigation_service_state.h>

namespace rgn {
/// Stack-only context for an admitted synchronous update. Inputs are borrowed;
/// the optional physical result belongs to this update and is published once.
/// Stages must not retain the context beyond the caller's update.
struct NavigationService::Implementation::StepContext {
    Implementation& service;
    Agent& target;
    NavigationAgentHandle handle;
    const MovementState& state;
    float deltaTime;
    const NavigationDrivenForecast* dynamics;
    std::optional<NavigationDrivenMovement> driven;
    /// Borrowed only for this update. The movement owner captures its prepared
    /// segment before completion can clear/replace the controller. finish() drops
    /// the receipt when no applicable physical proposal is returned.
    std::optional<engine_detail::DrivenStepReceipt>* drivenReceipt{};

    [[nodiscard]] NavigationServiceOutput finish(MovementCommand command = {}) const;
};
} // namespace rgn
