#include <beyond_the_stars/navigation/pathfinding/following/navigation_progress_monitor.h>

#include <cmath>
#include <cstddef>

namespace beyond_the_stars {

bool NavigationProgressMonitorSettings::valid() const noexcept {
    return std::isfinite(minimumProgressDistance) && minimumProgressDistance > 0.0F
           && std::isfinite(stallTimeoutSeconds) && stallTimeoutSeconds > 0.0F
           && std::isfinite(maximumSampleSeconds) && maximumSampleSeconds > 0.0F;
}

NavigationProgressMonitor::NavigationProgressMonitor(NavigationProgressMonitorSettings settings)
    : settings_(settings) {}

bool NavigationProgressMonitor::valid() const noexcept {
    return settings_.valid();
}

NavigationProgressSnapshot NavigationProgressMonitor::observe(float remainingDistance,
                                                              std::size_t pathPointIndex,
                                                              float deltaTime,
                                                              bool progressExpected) noexcept {
    if (!valid() || !std::isfinite(remainingDistance) || remainingDistance < 0.0F
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F) {
        reset();
        return snapshot();
    }

    const bool discontinuity = deltaTime > settings_.maximumSampleSeconds;
    const bool waypointAdvanced = initialized_ && pathPointIndex > pathPointIndex_;
    const bool distanceImproved =
        initialized_
        && remainingDistance <= referenceRemainingDistance_ - settings_.minimumProgressDistance;
    if (!initialized_ || !progressExpected || discontinuity || waypointAdvanced
        || distanceImproved) {
        referenceRemainingDistance_ = remainingDistance;
        pathPointIndex_ = pathPointIndex;
        secondsWithoutProgress_ = 0.0F;
        initialized_ = true;
        stalled_ = false;
        return snapshot();
    }

    secondsWithoutProgress_ += deltaTime;
    stalled_ = secondsWithoutProgress_ >= settings_.stallTimeoutSeconds;
    return snapshot();
}

void NavigationProgressMonitor::reset() noexcept {
    referenceRemainingDistance_ = 0.0F;
    secondsWithoutProgress_ = 0.0F;
    pathPointIndex_ = 0;
    initialized_ = false;
    stalled_ = false;
}

NavigationProgressSnapshot NavigationProgressMonitor::snapshot() const noexcept {
    return {stalled_ ? NavigationProgressStatus::stalled : NavigationProgressStatus::progressing,
            secondsWithoutProgress_,
            referenceRemainingDistance_,
            pathPointIndex_};
}

} // namespace beyond_the_stars
