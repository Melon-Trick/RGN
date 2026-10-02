#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/world/volume/volume.h>

#include <cstddef>
#include <memory>

namespace rgn::ffi_detail {
inline std::shared_ptr<const Volume> providerVolume(const RgnNavigationProvider* provider) {
    if (!provider || !provider->value)
        return {};
    const auto volume = std::dynamic_pointer_cast<const VolumeNavigationProvider>(provider->value);
    return volume ? volume->volume() : nullptr;
}
} // namespace rgn::ffi_detail
