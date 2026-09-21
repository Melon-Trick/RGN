#pragma once
#include <beyond_the_stars/motion/trajectory/navigation_trajectory_tracker.h>

#include <utility>
namespace beyond_the_stars {
/// Fluent tracker settings; no terminal build operation.
class TrajectoryTrackingSetup final {
public:
    TrajectoryTrackingSetup& maximumDeviation(float value) {
        value_.maximumDeviation = value;
        return *this;
    }
    TrajectoryTrackingSetup& targetMovementThreshold(float value) {
        value_.targetMovementThreshold = value;
        return *this;
    }
    TrajectoryTrackingSetup& projectionSpacing(float value) {
        value_.projectionSpacing = value;
        return *this;
    }
    TrajectoryTrackingSetup& maximumProjectionSamples(std::size_t value) {
        value_.maximumProjectionSamples = value;
        return *this;
    }
    [[nodiscard]] NavigationTrajectoryTrackingSettings settings() const {
        return value_;
    }

private:
    NavigationTrajectoryTrackingSettings value_;
};
template <class Configure>
[[nodiscard]] NavigationTrajectoryTrackingSettings
trajectoryTrackingSettings(Configure&& configure) {
    TrajectoryTrackingSetup setup;
    std::forward<Configure>(configure)(setup);
    return setup.settings();
}
} // namespace beyond_the_stars
