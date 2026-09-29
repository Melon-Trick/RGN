#pragma once
#include <beyond_the_stars/ffi/abi/native_api_internal.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>

#include <memory>

namespace beyond_the_stars::ffi_detail {
inline std::shared_ptr<const Volume> providerVolume(const BtsNavigationProvider* provider) {
    if (!provider || !provider->value)
        return {};
    const auto volume = std::dynamic_pointer_cast<const VolumeNavigationProvider>(provider->value);
    return volume ? volume->volume() : nullptr;
}
} // namespace beyond_the_stars::ffi_detail
