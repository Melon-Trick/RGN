#pragma once
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars::ffi_detail {
[[nodiscard]] Vec3 convert(BtsVec3 value) noexcept;
[[nodiscard]] BtsVec3 convert(Vec3 value) noexcept;
} // namespace beyond_the_stars::ffi_detail
