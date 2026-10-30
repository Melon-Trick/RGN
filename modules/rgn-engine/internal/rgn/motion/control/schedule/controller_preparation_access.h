#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <utility>

namespace rgn::motion_detail {
/// Only for exclusive, unpublished snapshots. Changes neither route cursors nor
/// progress/braking state; the support view is scoped to the private trial.
/// Validity and source geometry compatibility are checked by the preparation owner.
struct ControllerPreparationAccess {
    /// O(1) pure configuration observation for pre-callback admitted capture.
    /// No route/progress, identifiers, allocation or host oracle is accessed.
    static MovementControllerSettings settings(const MovementController& controller) noexcept {
        return controller.settings_;
    }
    static void mode(MovementController& controller, MovementPredictionMode mode) noexcept {
        controller.settings_.predictionMode = mode;
    }
    static void observe(MovementController& controller, MotionPlan view) noexcept {
        controller.motionPlan_ = std::move(view);
    }
};
} // namespace rgn::motion_detail
