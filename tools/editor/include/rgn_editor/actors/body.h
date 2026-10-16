#pragma once
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <vector>
namespace rgn_editor {
enum class BodyKind {
    capsule,
    box
};
[[nodiscard]] rgn::NavigationShape actorCollisionShape(BodyKind kind, float radius, float height);
[[nodiscard]] float bodyClearanceRadius(BodyKind kind, float radius, float height, bool ground);
/// Sphere around the body centre, also conservatively enclosing navigation clearance.
[[nodiscard]] float
bodyEnclosingRadius(BodyKind kind, float radius, float height, float navigationRadius);
[[nodiscard]] rgn::Aabb actorBounds(rgn::Vec3 feet, float radius, float height);
[[nodiscard]] std::vector<rgn::Triangle>
actorBodyGeometry(BodyKind kind, rgn::Vec3 feet, float radius, float height);
} // namespace rgn_editor
