#pragma once
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <memory>

struct BtsRetainedConstraint {
    std::shared_ptr<const beyond_the_stars::TrajectoryConstraint> value;
};

struct BtsNavigationTrajectory {
    beyond_the_stars::NavigationTrajectory value;
};

struct BtsMotionPlan {
    beyond_the_stars::MotionPlan value;
};

struct BtsNavigationAction {
    beyond_the_stars::NavigationPendingAction value;
};

struct BtsMovementController {
    std::unique_ptr<beyond_the_stars::MovementController> value;
};
