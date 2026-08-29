#pragma once

#include <BeyondTheStars/Navigation/Foundation/NavigationTypes.h>

namespace beyond_the_stars {

class NavigationQueryObserver {
public:
    virtual ~NavigationQueryObserver() = default;
    virtual void expanded(
        VolumeId volume, Int3 coordinate,
        float accumulatedCost) noexcept = 0;
};

} // namespace beyond_the_stars
