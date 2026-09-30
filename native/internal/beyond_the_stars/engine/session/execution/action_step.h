#pragma once
#include <beyond_the_stars/engine/session/execution/step_context.h>

#include <optional>

namespace beyond_the_stars {
/// One synchronous action step after service input admission. All inputs are
/// borrowed from the owning session; no callback or result may retain this context.
/// A result ends this update. nullopt permits ordinary movement in the same update
/// only after successful physical acknowledgement and destination certification.
struct NavigationService::Implementation::ActionStep {
    StepContext& step;
    const MovementState* proposal;

    [[nodiscard]] std::optional<NavigationServiceOutput> advance();

private:
    [[nodiscard]] std::optional<NavigationServiceOutput> admitProposal(MovementCommand& admitted);
    [[nodiscard]] NavigationServiceOutput interrupt(MovementCommand admitted);
    void validateLanding();
};
} // namespace beyond_the_stars
