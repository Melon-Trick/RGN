#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/plugin_api.h>
#include <beyond_the_stars/world/geometry/geometry_provider.h>
namespace beyond_the_stars::plugin_detail {
inline Vec3 convert(BtsVec3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline BtsVec3 convert(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline Int3 convert(BtsPluginInt3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline BtsPluginInt3 convert(Int3 value) noexcept {
    return {value.x, value.y, value.z};
}
inline Aabb convert(BtsAabb value) noexcept {
    return {convert(value.min), convert(value.max)};
}
inline BtsAabb convert(const Aabb& value) noexcept {
    return {convert(value.min), convert(value.max)};
}

inline NavigationTransform convert(BtsPluginTransform value) noexcept {
    return {convert(value.translation), convert(value.forward), convert(value.up)};
}
inline BtsPluginTransform convert(const NavigationTransform& value) noexcept {
    return {convert(value.translation), convert(value.forward), convert(value.up)};
}
} // namespace beyond_the_stars::plugin_detail
