#pragma once

#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>

namespace rgn::motion_detail {
/// Borrow a private controller for a speculative proposal, restoring tracking and
/// braking mode on every exit. The owner must not replace/clear its route or move
/// the controller while the scope exists. Output trajectories belong to the
/// caller and are not rolled back here. No host controller is published.
/// O(1) time/stack storage: bounded cursor/progress copies, no path/identifier
/// copy, allocation, callback or last-owner release. Physical rollout, terrain
/// queries and output allocation keep their separate costs and shared limits.
class ControllerProposalScope final {
public:
    explicit ControllerProposalScope(MovementController& controller) noexcept
        : controller_(controller), braking_(controller.isBraking()), tracking_(controller) {}
    ControllerProposalScope(const ControllerProposalScope&) = delete;
    ControllerProposalScope& operator=(const ControllerProposalScope&) = delete;
    ControllerProposalScope(ControllerProposalScope&&) = delete;
    ControllerProposalScope& operator=(ControllerProposalScope&&) = delete;
    ~ControllerProposalScope() {
        // Changing mode resets progress. Restore it first; tracking_'s subsequent
        // destruction restores the original monitor and cursors exactly once.
        controller_.braking(braking_);
    }

private:
    MovementController& controller_;
    bool braking_;
    ControllerStepTransaction tracking_;
};
} // namespace rgn::motion_detail
