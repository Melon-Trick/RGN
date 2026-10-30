#pragma once
#include <rgn/native_api.h>

#include <limits>
#include <stdexcept>

template <class Handle, class Configure, class Hint, class Velocity>
void verifyResidencyApi(Handle* owner, Configure configure, Hint hint, Velocity velocity) {
    auto require = [](bool value) {
        if (!value)
            throw std::runtime_error("residency ABI validation failed");
    };
    RgnNavigationResidencySettings settings = RGN_NAVIGATION_RESIDENCY_SETTINGS_INIT;
    require(configure(owner, &settings) == RGN_NAVIGATION_SUCCESS);
    require(configure(owner, nullptr) == RGN_NAVIGATION_INVALID_ARGUMENT);
    settings.struct_size = 0;
    require(configure(owner, &settings) == RGN_NAVIGATION_INVALID_ARGUMENT);
    settings.struct_size = sizeof(settings);
    settings.evict_under_pressure = 2;
    require(configure(owner, &settings) == RGN_NAVIGATION_INVALID_ARGUMENT);
    settings.evict_under_pressure = 0;
    settings.prediction_seconds = std::numeric_limits<float>::quiet_NaN();
    require(configure(owner, &settings) == RGN_NAVIGATION_INVALID_ARGUMENT);
    RgnNavigationResidencyHint data = RGN_NAVIGATION_RESIDENCY_HINT_INIT;
    require(hint(owner, 999, &data) == RGN_NAVIGATION_INVALID_ARGUMENT);
    data.pinned = 2;
    require(hint(owner, 999, &data) == RGN_NAVIGATION_INVALID_ARGUMENT);
    require(velocity(owner, 999, nullptr) == RGN_NAVIGATION_INVALID_ARGUMENT);
    const RgnVec3 invalid{std::numeric_limits<float>::infinity(), 0, 0};
    require(velocity(owner, 999, &invalid) == RGN_NAVIGATION_INVALID_ARGUMENT);
}
