#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/prediction/algorithm.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>

namespace rgn {
bool MovementController::anticipationRequired(const MovementState& state,
                                              float deltaTime,
                                              bool allowDiscrete) const {
    if (!settings_.maximumPredictionSteps || !motionPlan_ || !motionPlan_->constraint()
        || (!allowDiscrete && !hasTrajectory()) || braking_ || !valid() || !state.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0)
        return false;
    // Curvature anticipation does not certify the filtered response against support.
    // Driven composition can preview discrete plans and selects the existing
    // transient support-brake intent on refusal. Kinematic recovery preserves
    // its curve-only anticipation: repeating its discrete tracking command would
    // not change the failed motion. Both reuse this same coast calculation.
    // Avoid a rollout when coasting stays supported throughout the braking/jerk response
    // horizon. This is a broad-phase trigger, not a stopping-distance certificate.
    const float responseDistance = state.velocity.lengthSquared() / (2 * agent_.maximumDeceleration)
                                   + state.velocity.length()
                                         * (agent_.maximumAcceleration + agent_.maximumDeceleration)
                                         / agent_.maximumJerk;
    const auto coast = state.position + state.velocity.normalized(0) * responseDistance;
    const bool unsafe = !motionPlan_->constraint()->permitsSegment(
        state.position, coast, motionPlan_->clearanceRadius());
    if (unsafe || !allowDiscrete)
        return unsafe;
    // The driven caller can change heading while fitting later physical steps.
    // A safe chord along current velocity misses a nearby lateral boundary.
    // Reuse the provider's room hint (lateral on a surface), never inflate a
    // surface's vertical tube error or invent another geometry implementation.
    // Probe past the decision radius using configured tracking lookahead:
    // the default bounded room estimator underestimates its query horizon.
    // A short/non-finite hint only REQUESTS the existing bounded forecast; it
    // certifies neither future motion nor stopping. At rest finite zero room
    // cannot force endless speculative braking. Kinematic recovery is unchanged.
    // O(1) own scalar/stack work, at most one extra provider callback, no own
    // allocation/history. Its geometry/query budget, callbacks, allocations and
    // reclamation keep their costs. This is a trigger fix, not a CPU speedup.
    const float room =
        motionPlan_->constraint()->preferredRoom(state.position,
                                                 motionPlan_->clearanceRadius(),
                                                 responseDistance + settings_.lookAheadDistance);
    return !std::isfinite(room) || room < responseDistance;
}
bool MovementController::permitsPrediction(const MovementState& state,
                                           const MovementCommand& candidate,
                                           float deltaTime,
                                           motion_detail::TrackingPreviewWorkspace* workspace,
                                           bool recovery) {
    const auto* selected = prediction_detail::algorithm(settings_.predictionMode);
    if (!selected)
        return false;
    if (recovery && !selected->certifyRecoveries)
        return true;
    // A retained discrete corridor has the same physical step contract as a curve.
    // Geometric support of the current chord cannot certify the filtered next steps.
    // Reuse the selected prefix strategy and its existing N-step work limit: O(N)
    // step calls, O(1) checkpoint storage, no route copy or retained allocation.
    // Per-step geometry, callbacks, allocations and reclamation retain their own costs.
    if (!settings_.maximumPredictionSteps || braking_ || !motionPlan_ || !motionPlan_->constraint())
        return true;
    motion_detail::ControllerStepTransaction transaction(*this);
    const prediction_detail::Context context{
        *this,
        state,
        candidate,
        deltaTime,
        settings_.maximumPredictionSteps,
        [](MovementController& owner, const MovementState& value, float dt) {
            return owner.updateStep(value, dt, false);
        },
        [](MovementController& owner, const MovementState& value, float dt) {
            return owner.applyStep(value, dt, false, StepIntent::supportBrake);
        },
        workspace};
    return selected->permits(context);
}

MovementCommand MovementController::update(const MovementState& state, float deltaTime) {
    return updateWithPreview(state, deltaTime, nullptr);
}
MovementCommand
MovementController::updateWithPreview(const MovementState& state,
                                      float deltaTime,
                                      motion_detail::TrackingPreviewWorkspace* workspace) {
    bool anticipate{};
    {
        motion_detail::ControllerStepTransaction transaction(*this);
        auto result = updateStep(state, deltaTime, false);
        if (result.valid) {
            if (permitsPrediction(state, result, deltaTime, workspace)) {
                transaction.commit();
                return result;
            }
            // Curvature anticipation changes fitted tracking only. Repeating a
            // discrete command here would bypass the failed prefix through the
            // recovery policy, without changing the proposed physical motion.
            anticipate = hasTrajectory();
        } else {
            // Preserve the existing reactive recovery when no candidate exists.
            // In particular zero prediction, discrete/unconstrained paths and
            // caller-selected braking cannot enable a new anticipation attempt.
            anticipate = anticipationRequired(state, deltaTime);
        }
    }
    if (workspace)
        workspace->invalidate();
    if (anticipate) {
        motion_detail::ControllerStepTransaction transaction(*this);
        auto result = updateStep(state, deltaTime, true);
        if (result.valid && permitsPrediction(state, result, deltaTime, nullptr, true)) {
            transaction.commit();
            return result;
        }
    }
    // A physical avoidance displacement can make the tracking acceleration infeasible
    // at a support boundary while braking is still admissible. Keep the route and
    // progress monitor active: this is a certified command, not a declared arrival.
    if (braking_ || !motionPlan_ || !motionPlan_->constraint())
        return {};
    {
        motion_detail::ControllerStepTransaction transaction(*this);
        auto result = updateStep(state, deltaTime, false, true);
        if (result.valid && permitsPrediction(state, result, deltaTime, nullptr, true)) {
            transaction.commit();
            return result;
        }
    }
    // Terminal braking still needs a visible tracking target. If that target is
    // unavailable after displacement, use the existing physical step kernel with
    // an independent stop intent. This adds at most one bounded step attempt,
    // O(1) tracking snapshot/storage, no path copy or extra prediction horizon.
    // Shape/envelope/lattice certification and all support callbacks keep their
    // own costs and limits. Every failed attempt rolls back cursors/progress;
    // a valid hold remains stalled, never arrival, and changes no caller mode.
    motion_detail::ControllerStepTransaction transaction(*this);
    auto result = applyStep(state, deltaTime, false, StepIntent::supportBrake);
    if (result.valid && !permitsPrediction(state, result, deltaTime, nullptr, true))
        return {};
    if (result.valid)
        transaction.commit();
    return result;
}
} // namespace rgn

namespace rgn::motion_detail {
MovementCommand TrackingPreviewWorkspace::update(const MovementState& state) {
    reusable_ = reusable_ && identicalMovementState(state, expected_);
    try {
        return controller_.updateWithPreview(state, timeStep_, this);
    } catch (...) {
        reusable_ = false;
        throw;
    }
}
} // namespace rgn::motion_detail
