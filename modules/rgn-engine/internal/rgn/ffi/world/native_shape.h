#pragma once
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_shape.h>

#include <cstddef>
#include <optional>
namespace rgn::ffi_detail {
inline std::optional<NavigationShape> shapeOf(const RgnAvoidanceShape* source) {
    if (!validStructure(source, sizeof(*source)))
        return std::nullopt;
    NavigationShape shape;
    switch (source->type) {
        case RGN_AVOIDANCE_SPHERE:
            shape = NavigationShape::sphere(source->radius);
            break;
        case RGN_AVOIDANCE_CAPSULE:
            shape =
                NavigationShape::capsule(source->radius, source->half_height, convert(source->up));
            break;
        case RGN_AVOIDANCE_ORIENTED_BOX:
            shape = NavigationShape::orientedBox(
                convert(source->half_extents), convert(source->forward), convert(source->up));
            break;
        default:
            return std::nullopt;
    }
    return shape.valid() ? std::optional{shape} : std::nullopt;
}

} // namespace rgn::ffi_detail
