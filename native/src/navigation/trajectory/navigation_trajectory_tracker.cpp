#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/trajectory/navigation_trajectory_tracker.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace beyond_the_stars {

bool NavigationTrajectoryTrackingSettings::valid() const noexcept {
    return std::isfinite(maximumDeviation) && maximumDeviation >= 0.0F
           && std::isfinite(targetMovementThreshold) && targetMovementThreshold >= 0.0F
           && std::isfinite(projectionSpacing) && projectionSpacing > 0.0F
           && maximumProjectionSamples > 0;
}
NavigationTrajectoryTracker::NavigationTrajectoryTracker(
    NavigationTrajectoryTrackingSettings settings)
    : settings_(settings) {}
bool NavigationTrajectoryTracker::valid() const noexcept {
    return settings_.valid();
}
NavigationTrajectoryTrackingStatus
NavigationTrajectoryTracker::update(NavigationTrajectory& trajectory,
                                    const Volume& volume,
                                    Vec3 agentPosition,
                                    Vec3 targetPosition) {
    if (!valid() || !trajectory.valid() || !agentPosition.finite() || !targetPosition.finite())
        return NavigationTrajectoryTrackingStatus::invalid;
    if (!trajectory.validFor(volume))
        return NavigationTrajectoryTrackingStatus::replanRequired;
    const float length = trajectory.length();
    const std::size_t samples = std::min(
        settings_.maximumProjectionSamples,
        std::max<std::size_t>(
            2, static_cast<std::size_t>(std::ceil(length / settings_.projectionSpacing)) + 1));
    float bestSquared = std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < samples; ++index) {
        const float selected = length * static_cast<float>(index) / static_cast<float>(samples - 1);
        const auto sample = trajectory.sample(selected);
        if (!sample)
            continue;
        const float squared = distanceSquared(agentPosition, sample->position);
        if (squared < bestSquared) {
            bestSquared = squared;
            projectedDistance_ = selected;
        }
    }
    deviation_ = std::sqrt(bestSquared);
    if (!std::isfinite(deviation_) || deviation_ > settings_.maximumDeviation)
        return NavigationTrajectoryTrackingStatus::replanRequired;
    const bool moved =
        !hasTarget_ || distance(target_, targetPosition) >= settings_.targetMovementThreshold;
    target_ = targetPosition;
    hasTarget_ = true;
    if (!moved)
        return NavigationTrajectoryTrackingStatus::current;
    const auto status = trajectory.retarget(volume, targetPosition);
    return status == NavigationTrajectoryBuildStatus::success
               ? NavigationTrajectoryTrackingStatus::retargeted
               : NavigationTrajectoryTrackingStatus::replanRequired;
}
void NavigationTrajectoryTracker::reset() noexcept {
    target_ = {};
    hasTarget_ = false;
    projectedDistance_ = 0.0F;
    deviation_ = 0.0F;
}
} // namespace beyond_the_stars
