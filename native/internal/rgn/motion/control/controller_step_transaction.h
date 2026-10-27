#pragma once

#include <rgn/motion/control/movement_controller.h>

#include <cstddef>

namespace rgn::motion_detail {
/// Allocation-free value checkpoint of mutable tracking state only. Geometry,
/// identifiers, settings, mode and support ownership remain with the controller.
/// Restore only to the same unmoved controller, with its route/mode unchanged.
/// Capture/restore are O(1) time/storage and perform no callbacks or allocation.
class ControllerTrackingState final {
public:
    explicit ControllerTrackingState(const MovementController& controller) noexcept
        : suffixDistance_(controller.follower_.suffixDistance_),
          suffixCorrection_(controller.follower_.suffixCorrection_),
          cursor_(controller.follower_.cursor_),
          approachCorner_(controller.follower_.approachCorner_),
          trajectoryCursor_(controller.trajectoryCursor_), progress_(controller.progressMonitor_) {}
    void restore(MovementController& controller) const noexcept {
        controller.follower_.suffixDistance_ = suffixDistance_;
        controller.follower_.suffixCorrection_ = suffixCorrection_;
        controller.follower_.cursor_ = cursor_;
        controller.follower_.approachCorner_ = approachCorner_;
        controller.trajectoryCursor_ = trajectoryCursor_;
        controller.progressMonitor_ = progress_;
    }

private:
    double suffixDistance_, suffixCorrection_;
    std::size_t cursor_, approachCorner_;
    float trajectoryCursor_;
    NavigationProgressMonitor progress_;
};
/// Roll back only the mutable tracking state of update(). Does not copy the path, plan or
/// retained support and performs no allocation. The owner must not replace/clear its route
/// while this scope exists. Used when a consumer must reject a proposed physical step.
class ControllerStepTransaction final {
public:
    explicit ControllerStepTransaction(MovementController& controller) noexcept
        : controller_(controller), state_(controller) {}
    ControllerStepTransaction(const ControllerStepTransaction&) = delete;
    ControllerStepTransaction& operator=(const ControllerStepTransaction&) = delete;
    ControllerStepTransaction(ControllerStepTransaction&&) = delete;
    ControllerStepTransaction& operator=(ControllerStepTransaction&&) = delete;
    ~ControllerStepTransaction() {
        if (committed_)
            return;
        state_.restore(controller_);
    }
    void commit() noexcept {
        committed_ = true;
    }

private:
    MovementController& controller_;
    ControllerTrackingState state_;
    bool committed_{};
};
} // namespace rgn::motion_detail
