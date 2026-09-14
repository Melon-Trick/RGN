#include <beyond_the_stars/motion/following/navigation_progress_monitor.h>

#include <algorithm>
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
                                                              bool progressExpected,
                                                              float expectedSpeed,
                                                              bool waypointProgress) noexcept {
    if (!valid() || !std::isfinite(remainingDistance) || remainingDistance < 0.0F
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F) {
        reset();
        return snapshot();
    }

    const bool discontinuity = deltaTime > settings_.maximumSampleSeconds;
    const bool waypointAdvanced =
        waypointProgress && initialized_ && pathPointIndex > pathPointIndex_;
    // A deliberately slow approach must not need more than a whole stall window
    // to reach a fixed distance checkpoint. Still require strictly positive
    // observed progress: a stopped host cannot reset the timer by lowering speed.
    const float checkpoint = std::isfinite(expectedSpeed) && expectedSpeed > 0.0F
                                 ? std::min(settings_.minimumProgressDistance,
                                            expectedSpeed * settings_.stallTimeoutSeconds * 0.25F)
                                 : settings_.minimumProgressDistance;
    // Once stalled, crossing an old checkpoint by slow creep is not recovery.
    // Require fresh progress at the checkpoint/window rate as well. This avoids
    // alternating "moving/stalled" forever while two avoidance bodies deadlock.
    const bool recovering = !stalled_
                            || (previousRemainingDistance_ - remainingDistance)
                                   >= checkpoint * deltaTime / settings_.stallTimeoutSeconds;
    const bool distanceImproved = initialized_ && recovering
                                  && remainingDistance < referenceRemainingDistance_
                                  && referenceRemainingDistance_ - remainingDistance >= checkpoint;
    previousRemainingDistance_ = remainingDistance;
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
    if (!waypointProgress)
        pathPointIndex_ = pathPointIndex;
    stalled_ = secondsWithoutProgress_ >= settings_.stallTimeoutSeconds;
    return snapshot();
}

void NavigationProgressMonitor::reset() noexcept {
    referenceRemainingDistance_ = 0.0F;
    previousRemainingDistance_ = 0.0F;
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
