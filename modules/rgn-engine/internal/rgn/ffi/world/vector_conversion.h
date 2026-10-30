#pragma once
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>

namespace rgn::ffi_detail {
[[nodiscard]] Vec3 convert(RgnVec3 value) noexcept;
[[nodiscard]] RgnVec3 convert(Vec3 value) noexcept;
} // namespace rgn::ffi_detail
