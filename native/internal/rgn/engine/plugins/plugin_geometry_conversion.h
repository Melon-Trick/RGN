#pragma once
#include <rgn/navigation/foundation/navigation_transform.h>
#include <rgn/plugin_api.h>
#include <rgn/world/geometry/geometry_provider.h>
namespace rgn::plugin_detail {
inline Vec3 convert(RgnVec3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline RgnVec3 convert(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline Int3 convert(RgnPluginInt3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline RgnPluginInt3 convert(Int3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline Aabb convert(RgnAabb value) noexcept {
    return {convert(value.min), convert(value.max)};
}
inline RgnAabb convert(const Aabb& value) noexcept {
    return {convert(value.min), convert(value.max)};
}

inline NavigationTransform convert(RgnPluginTransform value) noexcept {
    return {convert(value.translation), convert(value.forward), convert(value.up)};
}
inline RgnPluginTransform convert(const NavigationTransform& value) noexcept {
    return {convert(value.translation), convert(value.forward), convert(value.up)};
}
} // namespace rgn::plugin_detail
