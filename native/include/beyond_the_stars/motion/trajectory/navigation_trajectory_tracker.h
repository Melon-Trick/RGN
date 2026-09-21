#pragma once
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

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
    float maximumDeviation{configuration::defaults::trajectory::tracking::maximumDeviation};
    /// Cumulative movement from the last successfully fitted target. Failed fits do
    /// not update this anchor; external endpoint changes invalidate its cached state.
    float targetMovementThreshold{
        configuration::defaults::trajectory::tracking::targetMovementThreshold};
    float projectionSpacing{configuration::defaults::trajectory::tracking::projectionSpacing};
    std::size_t maximumProjectionSamples{
        configuration::defaults::trajectory::tracking::maximumProjectionSamples};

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
