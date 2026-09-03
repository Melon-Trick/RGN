#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <cstddef>

namespace beyond_the_stars {

/// Current progress classification for an assigned route.
enum class NavigationProgressStatus {
    progressing,
    stalled,
};

/// Debounce policy for host-observed movement along a route.
struct NavigationProgressMonitorSettings {
    float minimumProgressDistance{
        configuration::defaults::runtime::controller::minimumProgressDistance};
    float stallTimeoutSeconds{configuration::defaults::runtime::controller::stallTimeoutSeconds};
    float maximumSampleSeconds{
        configuration::defaults::runtime::controller::maximumProgressSampleSeconds};

    [[nodiscard]] bool valid() const noexcept;
};

/// Immutable diagnostic state exposed after every progress observation.
struct NavigationProgressSnapshot {
    NavigationProgressStatus status{NavigationProgressStatus::progressing};
    float secondsWithoutProgress{};
    float referenceRemainingDistance{};
    std::size_t pathPointIndex{};
};

/// Stateful, allocation-free route-progress classifier.
///
/// Large host-time discontinuities establish a fresh baseline instead of being interpreted as a
/// stall. Progress is cumulative relative to the last accepted checkpoint, so sub-threshold
/// improvements across several updates still reset the timer.
class NavigationProgressMonitor final {
public:
    explicit NavigationProgressMonitor(NavigationProgressMonitorSettings settings = {});

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationProgressSnapshot observe(float remainingDistance,
                                                     std::size_t pathPointIndex,
                                                     float deltaTime,
                                                     bool progressExpected) noexcept;
    void reset() noexcept;
    [[nodiscard]] NavigationProgressSnapshot snapshot() const noexcept;

private:
    NavigationProgressMonitorSettings settings_;
    float referenceRemainingDistance_{};
    float secondsWithoutProgress_{};
    std::size_t pathPointIndex_{};
    bool initialized_{};
    bool stalled_{};
};

} // namespace beyond_the_stars
