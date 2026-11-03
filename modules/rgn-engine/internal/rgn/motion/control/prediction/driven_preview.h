#pragma once

#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/motion_driver_rollout.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>

namespace rgn::motion_detail {
enum class DrivenPreviewStatus {
    prefixComplete,
    refused,
    deferred,
    parked
};
struct DrivenPreviewResult {
    DrivenPreviewStatus status{DrivenPreviewStatus::prefixComplete};
    std::size_t modelSteps{};
    // Cause from the refused forecast step, never substituted for the actual
    // original-source preparation's own result. Other boundaries have no refusal.
    std::optional<NavigationDrivenStatus> refusal;
};
// Model-integration metadata must remain representable; this is not a new
// allowance or a refund. Producer-owned physical/work ledgers remain cumulative
// even when this calculation throws after a callback has consumed real work.
[[nodiscard]] inline std::size_t addDrivenModelSteps(std::size_t current, std::size_t extra) {
    if (extra > std::numeric_limits<std::size_t>::max() - current)
        throw std::overflow_error("driven model work is not representable");
    return current + extra;
}
[[nodiscard]] inline bool requiresDrivenPreview(const MovementController& controller,
                                                const IMotionDriverRollout& rollout,
                                                const NavigationDrivenSettings& settings,
                                                const NavigationDrivenState& observed,
                                                float interval) {
    return movementPredictionSupportsDriven(controller.predictionMode()) && controller.valid()
           && rollout.valid() && settings.valid() && observed.valid() && std::isfinite(interval)
           && interval > 0
           && ControllerIntentAccess::predict(controller, observed.movementState(), interval);
}
// One synchronous candidate calculation, NOT a publication/application callback.
// It receives the exact preceding accepted state. It may update tracking only
// on this controller, never replace/move/clear its route or reenter this owner.
// It owns its source validity, fitting, work debits and any isolated backend;
// no state/input/callback borrow escapes. Original exceptions propagate.
template <class Step>
concept DrivenPreviewStep =
    requires(Step& step, MovementController& controller, const NavigationDrivenState& state) {
        { step(controller, state) } -> std::same_as<DrivenStepPreparation>;
    };
// Caller checks validation/trigger before invoking this prefix. Configuration
// supplies its step bound; parked/deferred stop at their explicit boundary,
// never infer an arrival or permission beyond it. Refusal includes failed work.
// Tracking always rolls back, including exceptions; producer effects/work do not.
// For N configured steps: O(N) own copies/bookkeeping, O(1) stack, no allocation
// or retained history. Source capture/restore, fitting, geometry, callbacks,
// allocation and reclamation retain their separate costs. No CPU gain claimed.
template <DrivenPreviewStep Step>
[[nodiscard]] DrivenPreviewResult previewDrivenPrefix(MovementController& controller,
                                                      const NavigationDrivenState& observed,
                                                      Step&& step) {
    ControllerStepTransaction preview{controller};
    DrivenPreviewResult result;
    auto state = observed;
    for (std::size_t i = 0; i < ControllerIntentAccess::predictionSteps(controller); ++i) {
        const auto preparation = step(controller, state);
        const auto& movement = preparation.movement;
        result.modelSteps = addDrivenModelSteps(result.modelSteps, movement.modelSteps);
        if (preparation.deferredIntent)
            return {DrivenPreviewStatus::deferred, result.modelSteps, std::nullopt};
        if (!movement.movement.valid)
            return {DrivenPreviewStatus::refused, result.modelSteps, movement.status};
        state = movement.next;
        if (movement.status == NavigationDrivenStatus::parked)
            return {DrivenPreviewStatus::parked, result.modelSteps, std::nullopt};
    }
    return result;
}
// Composition supplies separate prefix and ORIGINAL-source preparations. The
// actual preparation receives only the factual refusal decision, never a future
// pose, grant or automatic retry. A complete candidate needs its source origin.
// Commit tracking/origin only after representable cumulative work is known;
// overflow/throw/refusal/defer restores tracking and leaves origin empty. This
// internal preparation is not an external physics/admission transaction.
// The selected-origin pointer and every controller/state/callback borrow last
// only for their synchronous call; neither producer may retain them.
// O(N) prefix + one actual callback, O(1) own stack/no allocation or history;
// underlying operations and their real effects/costs remain producer-owned.
template <class Step>
concept DrivenActualStep = requires(Step& step,
                                    MovementController& controller,
                                    const NavigationDrivenState& state,
                                    std::optional<NavigationDrivenStepOrigin>* origin) {
    { step(controller, state, false, origin) } -> std::same_as<DrivenStepPreparation>;
};
template <DrivenPreviewStep Preview, DrivenActualStep Actual>
[[nodiscard]] DrivenStepPreparation
preparePredictedDrivenMovement(MovementController& controller,
                               const NavigationDrivenState& observed,
                               bool previewRequired,
                               Preview&& preview,
                               Actual&& actual,
                               std::optional<NavigationDrivenStepOrigin>* origin) {
    if (origin)
        origin->reset();
    ControllerStepTransaction preparation{controller};
    const auto prefix = previewRequired ? previewDrivenPrefix(controller, observed, preview)
                                        : DrivenPreviewResult{};
    std::optional<NavigationDrivenStepOrigin> selected;
    auto result =
        actual(controller, observed, prefix.status == DrivenPreviewStatus::refused, &selected);
    result.movement.modelSteps = addDrivenModelSteps(result.movement.modelSteps, prefix.modelSteps);
    if (result.movement.movement.valid) {
        if (!selected || result.deferredIntent)
            throw std::logic_error("driven candidate has no unique source origin");
        if (origin)
            *origin = selected;
        preparation.commit();
    }
    return result;
}
} // namespace rgn::motion_detail
