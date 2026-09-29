#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstring>

namespace beyond_the_stars::ffi_detail {
Vec3 convert(BtsVec3 value) noexcept {
    return {value.x, value.y, value.z};
}

BtsVec3 convert(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}
} // namespace beyond_the_stars::ffi_detail
