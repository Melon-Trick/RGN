#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

/// Low-overhead port receiving search-expansion telemetry.
///
/// The contract belongs to Planning because search algorithms emit it. Observability provides
/// implementations without becoming a dependency of the algorithms it observes.
class NavigationQueryObserver {
public:
    NavigationQueryObserver() = default;
    NavigationQueryObserver(const NavigationQueryObserver&) = default;
    NavigationQueryObserver& operator=(const NavigationQueryObserver&) = default;
    NavigationQueryObserver(NavigationQueryObserver&&) = default;
    NavigationQueryObserver& operator=(NavigationQueryObserver&&) = default;
    virtual ~NavigationQueryObserver() = default;

    /// Records one expanded voxel; implementations must not throw.
    virtual void expanded(VolumeId volume, Int3 coordinate, float accumulatedCost) noexcept = 0;
};

} // namespace beyond_the_stars
