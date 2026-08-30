#pragma once

#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>

namespace beyond_the_stars {

enum class NavigationTrajectoryTrackingStatus {
    current,
    retargeted,
    replanRequired,
    invalid,
};

struct NavigationTrajectoryTrackingSettings {
    float maximumDeviation{1.0F};
    float targetMovementThreshold{0.25F};
    float projectionSpacing{0.25F};
    std::size_t maximumProjectionSamples{4'096};

    [[nodiscard]] bool valid() const noexcept;
};

class NavigationTrajectoryTracker final {
public:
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
