#include <rgn/motion/constraints/movement_state_identity.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>
#include <utility>

namespace rgn {
bool MovementController::anticipationRequired(const MovementState& state, float deltaTime) const {
    if (!settings_.maximumPredictionSteps || !motionPlan_ || !motionPlan_->constraint()
        || !hasTrajectory() || braking_ || !valid() || !state.valid() || !std::isfinite(deltaTime)
        || deltaTime <= 0)
        return false;
    // Curvature anticipation does not certify the filtered response against support.
    // Every fitted mode needs the same bounded physical preview when coasting is unsafe.
    // Avoid a rollout when coasting stays supported throughout the braking/jerk response
    // horizon. This is a broad-phase trigger, not a stopping-distance certificate.
    const float responseDistance = state.velocity.lengthSquared() / (2 * agent_.maximumDeceleration)
                                   + state.velocity.length()
                                         * (agent_.maximumAcceleration + agent_.maximumDeceleration)
                                         / agent_.maximumJerk;
    const auto coast = state.position + state.velocity.normalized(0) * responseDistance;
    return !motionPlan_->constraint()->permitsSegment(
        state.position, coast, motionPlan_->clearanceRadius());
}
bool MovementController::permitsTrackingPreview(
    const MovementState& state,
    const MovementCommand& candidate,
    float deltaTime,
    motion_detail::TrackingPreviewWorkspace* workspace) {
    if (!settings_.maximumPredictionSteps || braking_ || !motionPlan_ || !motionPlan_->constraint()
        || !hasTrajectory())
        return true;
    // Forecast the already certified candidate followed by the same reactive tracker.
    // A clear coasting chord does not bound a later turn: it can miss an obstacle
    // that the actual target-following response intersects. Independent straight
    // braking is also not a substitute for tracking over curved retained support.
    //
    // N=maximumPredictionSteps includes the candidate: at most N-1 speculative
    // physical steps, O(N) kernel calls and O(1) auxiliary/retained storage.
    // No route copy/allocation occurs here. Per-step shaping, float-lattice,
    // support callbacks and reclamation retain their separate costs. Snapshot
    // rollback restores ordered cursors and progress on return or exception;
    // callback effects and cooperative work debits are never refunded. Horizon
    // exhaustion certifies only this finite prefix, not safety beyond it, a
    // complete braking tail, or progress under host avoidance/contact/actions.
    motion_detail::ControllerStepTransaction transaction(*this);
    auto predicted = state;
    motion_detail::applyCommand(predicted, candidate, deltaTime);
    const auto expected = predicted;
    bool terminal = candidate.reachedPathEnd && predicted.velocity == Vec3{}
                    && predicted.acceleration == Vec3{};
    const bool reuse = workspace && std::exchange(workspace->reusable_, false);
    std::size_t first = 1;
    if (reuse) {
        // The previous N-step certificate already includes this candidate and
        // N-2 subsequent reactive steps. Slide it by appending only one new
        // tail step; the same physical kernel/certificate still decides it.
        // For S uninterrupted steps, successful-prefix work drops from O(SN)
        // to O(S+N); a rejection/displacement starts a fresh O(N) prefix.
        // Two physical states plus one tracking checkpoint use O(1) stack
        // memory independent of S/N. No command/path array is retained. These
        // bounds count kernel calls, excluding each kernel's geometry, lattice,
        // callbacks, allocation/reclamation and the output points' own storage.
        // Previously consumed work is never refunded; only redundant queries
        // of already certified immutable support disappear. Final rest needs
        // no further tail calls. Evidence belongs to the prediction-gate report.
        predicted = workspace->tail_;
        workspace->tailTracking_.restore(*this);
        terminal = workspace->terminal_;
        first = settings_.maximumPredictionSteps - 1;
    }
    for (std::size_t step = first; !terminal && step < settings_.maximumPredictionSteps; ++step) {
        const auto next = updateStep(predicted, deltaTime, false);
        if (!next.valid)
            return false;
        motion_detail::applyCommand(predicted, next, deltaTime);
        // Final rest is a fixed point of this retained, immutable tracking
        // problem. Do not spend the unused horizon querying repeated holds;
        // these callbacks can exhaust a host quota after the forecast is done.
        // This avoids O(remaining steps) kernel calls, retaining O(1) state;
        // each omitted call's own geometry/allocation costs remain separate.
        terminal =
            next.reachedPathEnd && predicted.velocity == Vec3{} && predicted.acceleration == Vec3{};
    }
    if (workspace && settings_.maximumPredictionSteps > 1) {
        workspace->expected_ = expected;
        workspace->tail_ = predicted;
        workspace->tailTracking_ = motion_detail::ControllerTrackingState(*this);
        workspace->terminal_ = terminal;
        workspace->reusable_ = true;
    }
    return true;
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
            if (permitsTrackingPreview(state, result, deltaTime, workspace)) {
                transaction.commit();
                return result;
            }
            anticipate = true;
        } else {
            // Preserve the existing reactive recovery when no candidate exists.
            // In particular zero prediction, discrete/unconstrained paths and
            // caller-selected braking cannot enable a new anticipation attempt.
            anticipate = anticipationRequired(state, deltaTime);
        }
    }
    if (workspace)
        workspace->reusable_ = false;
    if (anticipate) {
        motion_detail::ControllerStepTransaction transaction(*this);
        auto result = updateStep(state, deltaTime, true);
        if (result.valid) {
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
        if (result.valid) {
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
