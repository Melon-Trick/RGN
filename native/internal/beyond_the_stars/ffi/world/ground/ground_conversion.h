#pragma once
#include <beyond_the_stars/native_api.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif

#include <optional>

namespace beyond_the_stars::ffi_detail {
#if defined(BEYONDTHESTARS_HAS_GROUND)
[[nodiscard]] std::optional<GroundBuildSettings>
convertGroundSettings(const BtsGroundNavigationSettings* settings) noexcept;
void writeGroundInfo(BtsGroundNavigationInfo& output, const GroundField& field) noexcept;
#endif
} // namespace beyond_the_stars::ffi_detail
