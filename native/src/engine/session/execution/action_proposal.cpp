#include <beyond_the_stars/engine/session/execution/action_step.h>

#include <optional>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"

namespace beyond_the_stars {
std::optional<NavigationServiceOutput>
NavigationService::Implementation::ActionStep::admitProposal(MovementCommand& admitted) {
    if (!proposal) {
        auto output = finish();
        output.message = "external action requires an observed-state movement proposal";
        return output;
    }
    const bool unchanged = proposal->position == state.position
                           && proposal->velocity == state.velocity
                           && proposal->acceleration == state.acceleration;
    if (!service.actions.acceptsExternalProposal(*target.actionExecution, unchanged))
        return finish();
    // Physical acknowledgement validates the resumed model sweep below. Requiring
    // an extra stationary hold here would reject its exact published trajectory.
    if (target.reservationExecution && !dynamics) {
        const auto& gate = *target.reservationExecution;
        const double seconds = gate.table->info().seconds;
        target.reservationResult = gate.table->checkStep(
            gate.revision,
            gate.identity,
            gate.radius,
            {state.position + gate.centerOffset, seconds},
            {proposal->position + gate.centerOffset, seconds + static_cast<double>(deltaTime)});
        if (target.reservationResult->status != ReservationStatus::success)
            return finish();
    }
    admitted.valid = true;
    admitted.target = proposal->position;
    admitted.desiredVelocity = proposal->velocity;
    admitted.desiredAcceleration = proposal->acceleration;
    admitted.desiredForward = proposal->forward;
    admitted.desiredUp = proposal->up;
    admitted.desiredSpeed = proposal->velocity.length();
    admitted.desiredDirection = proposal->velocity.normalized(0);
    admitted.desiredJerk = (proposal->acceleration - state.acceleration) / deltaTime;
    return std::nullopt;
}
} // namespace beyond_the_stars
