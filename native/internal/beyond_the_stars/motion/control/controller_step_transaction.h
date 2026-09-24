#pragma once

#include <beyond_the_stars/motion/control/movement_controller.h>

#include <cstddef>

namespace beyond_the_stars::motion_detail {
/// Roll back only the mutable tracking state of update(). Does not copy the path, plan or
/// retained support and performs no allocation. The owner must not replace/clear its route
/// while this scope exists. Used when a consumer must reject a proposed physical step.
class ControllerStepTransaction final {
public:
    explicit ControllerStepTransaction(MovementController& controller) noexcept
        : controller_(controller), suffixDistance_(controller.follower_.suffixDistance_),
          suffixCorrection_(controller.follower_.suffixCorrection_),
          cursor_(controller.follower_.cursor_), trajectoryCursor_(controller.trajectoryCursor_),
          progress_(controller.progressMonitor_) {}
    ControllerStepTransaction(const ControllerStepTransaction&) = delete;
    ControllerStepTransaction& operator=(const ControllerStepTransaction&) = delete;
    ControllerStepTransaction(ControllerStepTransaction&&) = delete;
    ControllerStepTransaction& operator=(ControllerStepTransaction&&) = delete;
    ~ControllerStepTransaction() {
        if (committed_)
            return;
        controller_.follower_.suffixDistance_ = suffixDistance_;
        controller_.follower_.suffixCorrection_ = suffixCorrection_;
        controller_.follower_.cursor_ = cursor_;
        controller_.trajectoryCursor_ = trajectoryCursor_;
        controller_.progressMonitor_ = progress_;
    }
    void commit() noexcept {
        committed_ = true;
    }

private:
    MovementController& controller_;
    double suffixDistance_, suffixCorrection_;
    std::size_t cursor_;
    float trajectoryCursor_;
    NavigationProgressMonitor progress_;
    bool committed_{};
};
} // namespace beyond_the_stars::motion_detail
