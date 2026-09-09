#pragma once

#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>

namespace beyond_the_stars {

/// Maintenance decision after comparing a trajectory with live agent/target state.
enum class NavigationTrajectoryTrackingStatus {
    current,
    retargeted,
    replanRequired,
    invalid,
};

/// Deviation, target movement and bounded projection policy.
struct NavigationTrajectoryTrackingSettings {
    float maximumDeviation{1.0F};
    /// Cumulative movement from the last successfully fitted target. Failed fits do
    /// not update this anchor; external endpoint changes invalidate its cached state.
    float targetMovementThreshold{0.25F};
    float projectionSpacing{0.25F};
    std::size_t maximumProjectionSamples{4'096};

    [[nodiscard]] bool valid() const noexcept;
};

/// Stateful closest-point tracker and cheap retarget/replan decision service.
class NavigationTrajectoryTracker final {
public:
    /// Constructs a tracker with owned settings.
    explicit NavigationTrajectoryTracker(NavigationTrajectoryTrackingSettings settings = {});
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationTrajectoryTrackingStatus update(NavigationTrajectory& trajectory,
                                                            const Volume& volume,
                                                            Vec3 agentPosition,
                                                            Vec3 targetPosition);
    [[nodiscard]] float projectedDistance() const noexcept {
        return projectedDistance_;
    }
    [[nodiscard]] float deviation() const noexcept {
        return deviation_;
    }
    void reset() noexcept;

private:
    NavigationTrajectoryTrackingSettings settings_;
    Vec3 target_{};
    bool hasTarget_{};
    float projectedDistance_{};
    float deviation_{};
};

} // namespace beyond_the_stars
