#pragma once
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <memory>

struct RgnRetainedConstraint {
    std::shared_ptr<const rgn::TrajectoryConstraint> value;
};

struct RgnNavigationTrajectory {
    rgn::NavigationTrajectory value;
};

struct RgnMotionPlan {
    rgn::MotionPlan value;
};

struct RgnNavigationAction {
    rgn::NavigationPendingAction value;
};

struct RgnMovementController {
    std::unique_ptr<rgn::MovementController> value;
};
