#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/motion_driver_rollout.h>

#include <optional>

namespace rgn::motion_detail {
enum class DrivenIntentSelection {
    prepareBody,
    deferBody,
    unsupported
};
/// Composition selects a body strategy from the valid geometric intent, before
/// any rollout. Borrowed for one serialized call; no controller/source mutation,
/// reentry or publication. Called once at most; original exceptions propagate.
class IDrivenIntentSelection {
public:
    IDrivenIntentSelection() = default;
    virtual ~IDrivenIntentSelection() = default;
    IDrivenIntentSelection(const IDrivenIntentSelection&) = delete;
    IDrivenIntentSelection& operator=(const IDrivenIntentSelection&) = delete;
    IDrivenIntentSelection(IDrivenIntentSelection&&) = delete;
    IDrivenIntentSelection& operator=(IDrivenIntentSelection&&) = delete;
    [[nodiscard]] virtual DrivenIntentSelection select(const MovementCommand&) const = 0;
};
struct DrivenStepPreparation {
    NavigationDrivenMovement movement;
    /// A selected alternative, NOT a rejected body or permission to execute.
    /// The ordinary body has not been prepared; modelSteps/origin stay empty.
    /// Provisional tracking is restored before return. The owner must certify
    /// and admit its alternative under the same source/attempt/work ledger.
    std::optional<MovementCommand> deferredIntent;
};
/// Same validation and body path as driveMovementStep. A null selector chooses
/// the existing body. Deferral/invalid selection/throw never commits tracking;
/// an unknown selection refuses without falling through to another strategy.
/// Source/settings/support remain borrowed for this call; no view is retained.
/// O(1) own time/storage in addition to existing tracking/fitting costs, one
/// optional selector callback, no allocation. Callback/backend/oracle/reclamation
/// costs retain their owners. Deferral is not a retry or a work-credit refund.
[[nodiscard]] DrivenStepPreparation
prepareDrivenStep(MovementController&,
                  const IMotionDriverRollout&,
                  const NavigationDrivenSettings&,
                  const NavigationDrivenState&,
                  float deltaTime,
                  bool prefixRefused,
                  std::optional<NavigationDrivenStepOrigin>* origin,
                  const IDrivenIntentSelection* selection);

// One synchronous driven step through the existing tracking/support transaction.
// Composition supplies a rollout bound to this observed source. This primitive
// never performs recursive controller anticipation: its caller owns that preview
// and supplies the factual prefix-refusal decision explicitly. A refusal
// requests transient support braking for either retained representation; ordinary
// curve anticipation remains with geometric tracking, not this failure flag. Unsupported controller
// policies refuse before invoking the backend. Public driveMovement retains its stateless loop. On
// refusal/exception tracking rolls back; model work belongs to the caller's attempt and cannot be
// refunded by that rollback. origin is cleared before work and assigned only for a complete
// accepted proposal. No input view escapes. Successful return commits tracking only. A caller with
// further scene/source/ reservation admission must wrap this call in ControllerStepTransaction and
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
                  bool prefixRefused,
                  std::optional<NavigationDrivenStepOrigin>* origin);
} // namespace rgn::motion_detail
