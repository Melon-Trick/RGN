#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/navigation_trajectory_tracker.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <cmath>
#include <utility>

namespace rgn {
bool MovementControllerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F
           && std::isfinite(lookAheadDistance) && lookAheadDistance >= waypointTolerance
           && std::isfinite(slowdownDistance) && slowdownDistance > 0.0F && progress.valid()
           && motionPlan.valid() && validMovementPredictionMode(predictionMode)
           && std::isfinite(arrivalTolerance) && arrivalTolerance >= 0.F;
}

bool MovementState::valid() const noexcept {
    return validSupportState(support) && position.finite() && velocity.finite()
           && acceleration.finite() && forward.finite() && up.finite()
           && forward.lengthSquared() > 1.0e-8F && up.lengthSquared() > 1.0e-8F;
}

bool MovementController::valid() const noexcept {
    return agent_.valid() && settings_.valid();
}

MovementController::MovementController(NavigationAgentProfile agent,
                                       const MovementControllerSettings& settings)
    : agent_(std::move(agent)), settings_(settings), follower_({settings.waypointTolerance,
                                                                settings.lookAheadDistance,
                                                                agent_.maximumSpeed,
                                                                agent_.maximumAcceleration,
                                                                settings.slowdownDistance,
                                                                settings.arrivalTolerance}),
      progressMonitor_(settings.progress) {}

bool MovementController::setPath(Path path) {
    if (!valid() || !follower_.setPath(std::move(path)))
        return false;
    trajectory_.reset();
    motionPlan_.reset();
    finalDestination_ = true;
    trajectoryCursor_ = 0.0F;
    progressMonitor_.reset();
    braking_ = false;
    return true;
}

bool MovementController::setTrajectory(NavigationTrajectory trajectory) {
    if (!valid() || !trajectory.valid() || !follower_.setPath(trajectory.sourcePath()))
        return false;
    trajectory_ = std::move(trajectory);
    motionPlan_.reset();
    finalDestination_ = true;
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
    braking_ = false;
    return true;
}

bool MovementController::setMotionPlan(MotionPlan plan, bool finalDestination) {
    if (plan.status() == MotionPlanStatus::invalid
        || plan.status() == MotionPlanStatus::incompatibleBody
        || plan.status() == MotionPlanStatus::invalidCorridor
        || plan.status() == MotionPlanStatus::requiresActionSplit || plan.segmentCount() != 1
        || !valid() || !follower_.setSharedPath(plan.sharedPath()))
        return false;
    trajectory_.reset();
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
    motionPlan_ = std::move(plan);
    finalDestination_ = finalDestination;
    braking_ = false;
    return true;
}

NavigationTrajectoryBuildStatus MovementController::retargetTrajectory(const Volume& volume,
                                                                       Vec3 destination) {
    if (!trajectory_)
        return NavigationTrajectoryBuildStatus::invalidPath;
    const auto status = trajectory_->retarget(volume, destination);
    if (status == NavigationTrajectoryBuildStatus::success) {
        static_cast<void>(follower_.setPath(trajectory_->sourcePath()));
        progressMonitor_.reset();
    }
    return status;
}

NavigationTrajectoryTrackingStatus MovementController::maintainTrajectory(const Volume& volume,
                                                                          Vec3 agentPosition,
                                                                          Vec3 targetPosition) {
    if (!trajectory_)
        return NavigationTrajectoryTrackingStatus::invalid;
    const auto status =
        trajectoryTracker_.update(*trajectory_, volume, agentPosition, targetPosition);
    if (status == NavigationTrajectoryTrackingStatus::retargeted) {
        static_cast<void>(follower_.setPath(trajectory_->sourcePath()));
        progressMonitor_.reset();
    }
    return status;
}

void MovementController::clear() noexcept {
    braking_ = false;
    follower_.clear();
    trajectory_.reset();
    motionPlan_.reset();
    trajectoryCursor_ = 0.0F;
    trajectoryTracker_.reset();
    progressMonitor_.reset();
}

} // namespace rgn
