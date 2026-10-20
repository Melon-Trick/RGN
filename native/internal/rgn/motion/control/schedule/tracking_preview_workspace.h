#pragma once

#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/movement_controller.h>

#include <utility>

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
    TrackingPreviewWorkspace(TrackingPreviewWorkspace&&) = delete;
    TrackingPreviewWorkspace& operator=(TrackingPreviewWorkspace&&) = delete;
    ~TrackingPreviewWorkspace() = default;
    [[nodiscard]] MovementCommand update(const MovementState& state);
    void invalidate() noexcept {
        reusable_ = false;
    }
    /// Consume the previous immutable tracking prefix. The owning controller must
    /// be the same unmoved instance; policy, route, step and support stay fixed.
    bool restoreTail(MovementState& state, bool& terminal) noexcept {
        if (!std::exchange(reusable_, false))
            return false;
        state = tail_;
        tailTracking_.restore(controller_);
        terminal = terminal_;
        return true;
    }
    void
    remember(const MovementState& expected, const MovementState& tail, bool terminal) noexcept {
        expected_ = expected;
        tail_ = tail;
        tailTracking_ = ControllerTrackingState(controller_);
        terminal_ = terminal;
        reusable_ = true;
    }

private:
    MovementController& controller_;
    float timeStep_;
    ControllerTrackingState tailTracking_;
    MovementState expected_, tail_;
    bool reusable_{}, terminal_{};
};
} // namespace rgn::motion_detail
