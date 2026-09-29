#pragma once

#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <memory>

namespace beyond_the_stars::ffi_detail {
inline std::shared_ptr<const Volume> providerVolume(const BtsNavigationProvider* provider) {
    if (!provider || !provider->value)
        return {};
    const auto volume = std::dynamic_pointer_cast<const VolumeNavigationProvider>(provider->value);
    return volume ? volume->volume() : nullptr;
}
} // namespace beyond_the_stars::ffi_detail
