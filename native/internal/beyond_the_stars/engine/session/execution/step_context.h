#pragma once
#include <beyond_the_stars/engine/session/navigation_service_state.h>

namespace beyond_the_stars {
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

    [[nodiscard]] NavigationServiceOutput finish(MovementCommand command = {}) const;
};
} // namespace beyond_the_stars
