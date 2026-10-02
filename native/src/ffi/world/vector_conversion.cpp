#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstring>

namespace rgn::ffi_detail {
Vec3 convert(RgnVec3 value) noexcept {
    return {value.x, value.y, value.z};
}

RgnVec3 convert(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}
} // namespace rgn::ffi_detail
