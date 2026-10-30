#pragma once
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif

#include <optional>

namespace rgn::ffi_detail {
#if defined(RGN_HAS_GROUND)
[[nodiscard]] std::optional<GroundBuildSettings>
convertGroundSettings(const RgnGroundNavigationSettings* settings) noexcept;
void writeGroundInfo(RgnGroundNavigationInfo& output, const GroundField& field) noexcept;
#endif
} // namespace rgn::ffi_detail
