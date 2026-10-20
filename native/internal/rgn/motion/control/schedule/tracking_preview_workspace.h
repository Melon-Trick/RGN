#pragma once

#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>

namespace rgn::motion_detail {
/// Sliding certificate for one synchronous ordinary rollout. The caller borrows
/// one unmoved, isolated controller with a fixed route, settings, braking mode
/// and timestep. Neither observers nor support callbacks may reenter/change it.
/// The retained support obeys TrajectoryConstraint's stable-snapshot contract.
/// Geometry, routes and callback effects are never copied or refunded.
/// Only a bit-identical next physical state can reuse the already certified
/// reactive prefix. Displacement, rejection or exceptions invalidate it.
/// This scope owns O(1) stack state; it adds no retained controller/agent memory,
/// heap allocation or shared cache. Query cancellation remains with the rollout.
class TrackingPreviewWorkspace final {
public:
    TrackingPreviewWorkspace(MovementController& controller, float timeStep) noexcept
        : controller_(controller), timeStep_(timeStep), tailTracking_(controller) {}
    TrackingPreviewWorkspace(const TrackingPreviewWorkspace&) = delete;
    TrackingPreviewWorkspace& operator=(const TrackingPreviewWorkspace&) = delete;
    [[nodiscard]] MovementCommand update(const MovementState& state);

private:
    friend class rgn::MovementController;
    MovementController& controller_;
    float timeStep_;
    ControllerTrackingState tailTracking_;
    MovementState expected_, tail_;
    bool reusable_{}, terminal_{};
};
} // namespace rgn::motion_detail
