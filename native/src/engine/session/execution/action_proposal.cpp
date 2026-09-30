#include <beyond_the_stars/engine/session/execution/action_step.h>

#include <optional>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"

namespace beyond_the_stars {
std::optional<NavigationServiceOutput>
NavigationService::Implementation::ActionStep::admitProposal(MovementCommand& admitted) {
    if (!proposal) {
        auto output = step.finish();
        output.message = "external action requires an observed-state movement proposal";
        return output;
    }
    const bool unchanged = proposal->position == step.state.position
                           && proposal->velocity == step.state.velocity
                           && proposal->acceleration == step.state.acceleration;
    if (!step.service.actions.acceptsExternalProposal(*step.target.actionExecution, unchanged))
        return step.finish();
    // Physical acknowledgement validates the resumed model sweep below. Requiring
    // an extra stationary hold here would reject its exact published trajectory.
    if (step.target.reservationExecution && !step.dynamics) {
        const auto& gate = *step.target.reservationExecution;
        const double seconds = gate.table->info().seconds;
        step.target.reservationResult =
            gate.table->checkStep(gate.revision,
                                  gate.identity,
                                  gate.radius,
                                  {step.state.position + gate.centerOffset, seconds},
                                  {proposal->position + gate.centerOffset,
                                   seconds + static_cast<double>(step.deltaTime)});
        if (step.target.reservationResult->status != ReservationStatus::success)
            return step.finish();
    }
    admitted.valid = true;
    admitted.target = proposal->position;
    admitted.desiredVelocity = proposal->velocity;
    admitted.desiredAcceleration = proposal->acceleration;
    admitted.desiredForward = proposal->forward;
    admitted.desiredUp = proposal->up;
    admitted.desiredSpeed = proposal->velocity.length();
    admitted.desiredDirection = proposal->velocity.normalized(0);
    admitted.desiredJerk = (proposal->acceleration - step.state.acceleration) / step.deltaTime;
    return std::nullopt;
}
} // namespace beyond_the_stars
