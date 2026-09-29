#pragma once
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>

#include <cstddef>
#include <optional>
namespace beyond_the_stars::ffi_detail {
inline std::optional<NavigationShape> shapeOf(const BtsAvoidanceShape* source) {
    if (!validStructure(source, sizeof(*source)))
        return std::nullopt;
    NavigationShape shape;
    switch (source->type) {
        case BTS_AVOIDANCE_SPHERE:
            shape = NavigationShape::sphere(source->radius);
            break;
        case BTS_AVOIDANCE_CAPSULE:
            shape =
                NavigationShape::capsule(source->radius, source->half_height, convert(source->up));
            break;
        case BTS_AVOIDANCE_ORIENTED_BOX:
            shape = NavigationShape::orientedBox(
                convert(source->half_extents), convert(source->forward), convert(source->up));
            break;
        default:
            return std::nullopt;
    }
    return shape.valid() ? std::optional{shape} : std::nullopt;
}

} // namespace beyond_the_stars::ffi_detail
