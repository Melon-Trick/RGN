#pragma once

#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/motion_driver_rollout.h>

#include <optional>

namespace rgn::motion_detail {
// One synchronous driven step through the existing tracking/support transaction.
// Composition supplies a rollout bound to this observed source. This primitive
// never performs recursive controller anticipation: its caller owns that preview
// and supplies anticipate explicitly. Unsupported controller policies refuse
// before invoking the backend. Public driveMovement retains its stateless loop.
// On refusal/exception tracking rolls back; model work belongs to the caller's
// attempt and cannot be refunded by that rollback. origin is cleared before work
// and assigned only for a complete accepted proposal. No input view escapes.
// Successful return commits tracking only. A caller with further scene/source/
// reservation admission must wrap this call in ControllerStepTransaction and
// commit that outer scope only after all admission succeeds. Serialize calls;
// never clear/replace/move the controller or its plan during these transactions.
// This internal publication is not an external physics transaction or a route,
// contact, parking or later-live source certificate. The host applies controls
// once after its admission, retaining its sole body authority and actual receipt.
// O(1) own value/checkpoint storage;tracking/oracle/fitter/backend traversal,
// callbacks, allocations, exception diagnostics and reclamation keep their costs.
// No optimization or new public SDK capability is introduced.
[[nodiscard]] NavigationDrivenMovement
driveMovementStep(MovementController& controller,
                  const IMotionDriverRollout& rollout,
                  const NavigationDrivenSettings& settings,
                  const NavigationDrivenState& observed,
                  float deltaTime,
                  bool anticipate,
                  std::optional<NavigationDrivenStepOrigin>* origin);
} // namespace rgn::motion_detail
