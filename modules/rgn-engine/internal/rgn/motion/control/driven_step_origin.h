#pragma once
#include <rgn/motion/control/navigation_driven_motion.h>

#include <optional>

namespace rgn::motion_detail {
// Computational producer of the applicable body, independent of completion,
// model work or terrain provenance. It is never an actuator command, capability,
// collision certificate, physical observation or permission to advance a World.
enum class DrivenStepOrigin {
    model,
    hostParking,
    reservedHold,
    actionPrediction,
    observedActionAcknowledgement
};

// Existing synchronous controller execution with an additional per-call fact.
// Clear the caller's receipt before validation/callbacks, including exceptions;
// publish it only with an applicable body after the existing admission gates.
// Controller progress/rollback and model purity/concurrency contracts are those
// of the public adapters. Never retain the output reference or share it between
// concurrent calls. Preview work cannot replace the actual step's producer.
// Metadata uses O(1) time/stack, with no retained state or allocation. Fitting,
// previews, queries, callbacks, rollback and host effects retain their owners
// and costs. This is contract extraction, not a performance improvement.
[[nodiscard]] NavigationDrivenMovement
driveMovementWithOrigin(MovementController& controller,
                        const INavigationMotionModel& model,
                        const NavigationDrivenSettings& settings,
                        const NavigationDrivenState& observed,
                        float deltaTime,
                        std::optional<DrivenStepOrigin>& origin);
[[nodiscard]] NavigationReservedDrivenMovement
executeReservedDrivenMovementWithOrigin(MovementController& controller,
                                        const INavigationMotionModel& model,
                                        const NavigationDrivenSettings& dynamics,
                                        const NavigationDrivenState& observed,
                                        const NavigationReservationExecution& execution,
                                        float deltaTime,
                                        std::optional<DrivenStepOrigin>& origin);
} // namespace rgn::motion_detail
