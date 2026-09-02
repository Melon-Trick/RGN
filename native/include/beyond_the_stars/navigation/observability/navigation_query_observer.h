#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

/// Low-overhead optional callback receiving search-expansion telemetry.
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
