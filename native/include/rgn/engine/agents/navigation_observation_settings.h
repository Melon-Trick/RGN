#pragma once
#include <rgn/navigation/configuration/navigation_defaults.h>

#include <cmath>
namespace rgn {
/// Host-observed route tracking. No locomotion bypasses controllers and action executors.
struct NavigationObservationSettings {
    bool noLocomotion{};
    bool replanOnDeviation{};
    float maximumDeviation{configuration::defaults::trajectory::tracking::maximumDeviation};
    float replanIntervalSeconds{configuration::defaults::runtime::navigator::replanCheckInterval};
    [[nodiscard]] bool valid() const noexcept {
        return std::isfinite(maximumDeviation) && maximumDeviation >= 0.0F
               && std::isfinite(replanIntervalSeconds) && replanIntervalSeconds > 0.0F;
    }
};
} // namespace rgn
