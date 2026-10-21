#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_preparation.h>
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
    // Cold prepared-copy admission: legacy handles retain one pointer, not a full
    // reservation. Prepared copies allocate/charge that descriptor only when needed.
    // O(1) extra lookup/storage; allocation and reclamation remain separate costs.
    // Reverse destruction frees the controller before its identifier/owner charge.
    std::unique_ptr<rgn::RetainedMemoryBudget::Reservation> preparationStorage;
    std::unique_ptr<rgn::MovementController> value;
};

struct RgnPreparedMovement {
    std::shared_ptr<rgn::RetainedMemoryBudget> budget;
    rgn::PreparedMovementController value;
};
