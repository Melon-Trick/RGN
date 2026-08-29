#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {

class NavigationQueryObserver {
public:
    virtual ~NavigationQueryObserver() = default;
    virtual void expanded(
        VolumeId volume, Int3 coordinate,
        float accumulatedCost) noexcept = 0;
};

} // namespace beyond_the_stars
