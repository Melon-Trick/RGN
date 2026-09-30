#pragma once
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>

#include <optional>

namespace beyond_the_stars {
/// One synchronous action step after service input admission. All inputs are
/// borrowed from the owning session; no callback or result may retain this context.
/// A result ends this update. nullopt permits ordinary movement in the same update
/// only after successful physical acknowledgement and destination certification.
struct NavigationService::Implementation::ActionStep {
    Implementation& service;
    Agent& target;
    NavigationAgentHandle handle;
    const MovementState& state;
    float deltaTime;
    const NavigationDrivenForecast* dynamics;
    const MovementState* proposal;

    [[nodiscard]] std::optional<NavigationServiceOutput> advance();

private:
    [[nodiscard]] NavigationServiceOutput finish(MovementCommand command = {}) const;
    [[nodiscard]] std::optional<NavigationServiceOutput> admitProposal(MovementCommand& admitted);
    [[nodiscard]] NavigationServiceOutput interrupt(MovementCommand admitted);
    void validateLanding();
};
} // namespace beyond_the_stars
