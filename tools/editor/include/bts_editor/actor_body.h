#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <vector>
namespace bts_editor {
enum class BodyKind {
    capsule,
    box
};
[[nodiscard]] beyond_the_stars::NavigationShape
actorCollisionShape(BodyKind kind, float radius, float height);
[[nodiscard]] float bodyClearanceRadius(BodyKind kind, float radius, float height, bool ground);
[[nodiscard]] float
reservationBodyRadius(BodyKind kind, float radius, float height, float navigationRadius);
[[nodiscard]] beyond_the_stars::Aabb
actorBounds(beyond_the_stars::Vec3 feet, float radius, float height);
[[nodiscard]] std::vector<beyond_the_stars::Triangle>
actorBodyGeometry(BodyKind kind, beyond_the_stars::Vec3 feet, float radius, float height);
} // namespace bts_editor
