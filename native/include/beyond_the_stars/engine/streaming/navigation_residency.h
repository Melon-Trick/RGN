#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <cmath>

namespace beyond_the_stars {

/// Opt-in terrain anticipation and replacement. Distances use world units, costs use ms.
struct NavigationResidencySettings {
    float predictionSeconds{configuration::defaults::runtime::residency::predictionSeconds};
    float retentionDistance{configuration::defaults::runtime::residency::retentionDistance};
    float rebuildCostWeight{configuration::defaults::runtime::residency::rebuildCostWeight};
    bool evictUnderPressure{configuration::defaults::runtime::residency::evictUnderPressure};

    NavigationResidencySettings& prediction(float seconds) noexcept {
        predictionSeconds = seconds;
        return *this;
    }
    NavigationResidencySettings& retention(float distance) noexcept {
        retentionDistance = distance;
        return *this;
    }
    NavigationResidencySettings& rebuildWeight(float distancePerMillisecond) noexcept {
        rebuildCostWeight = distancePerMillisecond;
        return *this;
    }
    NavigationResidencySettings& eviction(bool enabled = true) noexcept {
        evictUnderPressure = enabled;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return std::isfinite(predictionSeconds) && predictionSeconds >= 0
               && std::isfinite(retentionDistance) && retentionDistance >= 0
               && std::isfinite(rebuildCostWeight) && rebuildCostWeight >= 0;
    }
};

/// Pins protect resident corridor terrain. Unloaded pins request admission within hard limits.
struct NavigationResidencyHint {
    float rebuildCostMs{};
    bool pinned{};

    NavigationResidencyHint& rebuildCost(float milliseconds) noexcept {
        rebuildCostMs = milliseconds;
        return *this;
    }
    NavigationResidencyHint& pin(bool enabled = true) noexcept {
        pinned = enabled;
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        return std::isfinite(rebuildCostMs) && rebuildCostMs >= 0;
    }
};

} // namespace beyond_the_stars
