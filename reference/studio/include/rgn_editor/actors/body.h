#pragma once
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <vector>
namespace rgn_editor {
enum class BodyKind {
    capsule,
    box
};
/// Upright primitives centred at feet + (0,0,height/2). Known identities and
/// finite strictly positive dimensions are required; invalid values throw.
/// A capsule shorter than its diameter has no cylindrical span: its conservative
/// sphere retains radius, so it may extend below the nominal feet anchor.
[[nodiscard]] rgn::NavigationShape actorCollisionShape(BodyKind kind, float radius, float height);
[[nodiscard]] float bodyClearanceRadius(BodyKind kind, float radius, float height, bool ground);
/// Sphere around the body centre, also conservatively enclosing navigation clearance.
[[nodiscard]] float
bodyEnclosingRadius(BodyKind kind, float radius, float height, float navigationRadius);
/// Enclose the collision primitive and foot-relative rendered mesh, including
/// their distinct binary32 addition orders. No metric padding is introduced.
[[nodiscard]] rgn::Aabb actorBounds(BodyKind kind, rgn::Vec3 feet, float radius, float height);
[[nodiscard]] std::vector<rgn::Triangle>
actorBodyGeometry(BodyKind kind, rgn::Vec3 feet, float radius, float height);
} // namespace rgn_editor
