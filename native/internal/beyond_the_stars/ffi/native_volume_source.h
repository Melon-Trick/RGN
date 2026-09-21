#pragma once
#include <beyond_the_stars/ffi/native_api_internal.h>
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
/// A live Volume or an immutable provider generation; neither is copied by this transport owner.
struct BtsSpatialQueries {
    std::shared_ptr<const beyond_the_stars::Volume> value;
};
