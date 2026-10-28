#include <rgn/navigation/foundation/math_constants.h>
#include <rgn/navigation/foundation/navigation_shape.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/actors/body.h>
#include <rgn_editor/geometry/scene_object.h>

namespace rgn_editor {
using namespace rgn;
namespace {
float hemisphereCenter(const NavigationShape& geometry, float height, std::size_t side) {
    return geometry.halfHeight == 0 ? height * .5F
           : side == 0              ? geometry.radius
                                    : height - geometry.radius;
}
} // namespace
NavigationShape actorCollisionShape(BodyKind kind, float radius, float height) {
    if (!std::isfinite(radius) || radius <= 0 || !std::isfinite(height) || height * .5F <= 0)
        throw std::runtime_error("Dimensions corporelles invalides");
    if (kind == BodyKind::box)
        return NavigationShape::orientedBox({radius, radius, height * .5F});
    if (kind == BodyKind::capsule)
        return NavigationShape::capsule(radius, std::max(0.F, height * .5F - radius));
    throw std::runtime_error("Forme corporelle invalide");
}
float bodyClearanceRadius(BodyKind kind, float radius, float height, bool ground) {
    const auto geometry = actorCollisionShape(kind, radius, height);
    if (ground)
        return kind == BodyKind::box ? std::hypot(radius, radius) : radius;
    // Conservatively enclose a Volume body's geometry around its feet anchor.
    return geometry.boundingRadius() + height * .5F;
}
Aabb actorBounds(BodyKind kind, Vec3 feet, float radius, float height) {
    const auto geometry = actorCollisionShape(kind, radius, height);
    const auto center = feet + Vec3{0, 0, height * .5F};
    if (!feet.finite() || !center.finite())
        throw std::runtime_error("Corps invalide");
    // Three native support calculations: O(1) time/stack, no allocation,
    // retained state or world query. Enclose the actual primitive, including a
    // compact capsule's conservative sphere. Rendering, collection, callbacks
    // and reclamation retain their separate costs; no speedup is claimed.
    const Vec3 extent{geometry.supportRadius({1, 0, 0}),
                      geometry.supportRadius({0, 1, 0}),
                      geometry.supportRadius({0, 0, 1})};
    const Aabb collision{center - extent, center + extent};
    const auto mesh =
        kind == BodyKind::box
            ? Aabb{feet + Vec3{-radius, -radius, 0}, feet + Vec3{radius, radius, height}}
            : Aabb{feet + Vec3{-radius, -radius, hemisphereCenter(geometry, height, 0) - radius},
                   feet + Vec3{radius, radius, hemisphereCenter(geometry, height, 1) + radius}};
    const auto result = collision.merged(mesh);
    if (!result.valid())
        throw std::runtime_error("Corps invalide");
    return result;
}
float bodyEnclosingRadius(BodyKind kind, float radius, float height, float navigationRadius) {
    return std::max(navigationRadius, actorCollisionShape(kind, radius, height).boundingRadius());
}
std::vector<Triangle> actorBodyGeometry(BodyKind kind, Vec3 feet, float radius, float height) {
    const auto geometry = actorCollisionShape(kind, radius, height);
    // Validate both world-space construction orders before allocating mesh output.
    static_cast<void>(actorBounds(kind, feet, radius, height));
    if (kind == BodyKind::box) {
        auto object = makeObject(ObjectKind::box, feet);
        object.transform[0] = 2 * radius;
        object.transform[5] = 2 * radius;
        object.transform[10] = height;
        return objectGeometry(object);
    }
    // Retain the existing visualization topology: H=6 hemisphere intervals and
    // S=16 azimuth sectors, R=2(H+1) rings. O(R*S) output/time, O(R) stack;
    // vector allocation/growth/reclamation excluded. These fixed display samples
    // neither approximate collision checks nor override physical user settings.
    constexpr std::size_t hemisphereSteps = 6;
    constexpr int sectors = 16;
    std::array<std::pair<float, float>, 2 * (hemisphereSteps + 1)> rings{};
    const float cap = geometry.radius;
    for (std::size_t side = 0; side < 2; ++side)
        for (std::size_t j = 0; j <= hemisphereSteps; ++j) {
            const float angle =
                math::pi * static_cast<float>(j) / static_cast<float>(2 * hemisphereSteps)
                - (side == 0 ? math::pi * .5F : 0);
            const bool pole = (side == 0 && j == 0) || (side == 1 && j == hemisphereSteps);
            // Native capsule hemispheres share the same centre when its
            // cylindrical span vanishes. A flattened ellipsoid would omit
            // part of the unchanged conservative collision sphere.
            const float center = hemisphereCenter(geometry, height, side);
            rings[side * (hemisphereSteps + 1) + j] = {pole ? 0.F : radius * std::cos(angle),
                                                       center + cap * std::sin(angle)};
        }
    std::vector<Triangle> result;
    for (std::size_t ring = 1; ring < rings.size(); ++ring) {
        const auto [r0, z0] = rings[ring - 1];
        const auto [r1, z1] = rings[ring];
        if (r0 == r1 && z0 == z1)
            continue;
        for (int segment = 0; segment < sectors; ++segment) {
            const float a = math::tau * static_cast<float>(segment) / static_cast<float>(sectors),
                        b = math::tau * static_cast<float>(segment + 1)
                            / static_cast<float>(sectors);
            const Vec3 p = feet + Vec3{r0 * std::cos(a), r0 * std::sin(a), z0},
                       q = feet + Vec3{r0 * std::cos(b), r0 * std::sin(b), z0},
                       s = feet + Vec3{r1 * std::cos(a), r1 * std::sin(a), z1},
                       t = feet + Vec3{r1 * std::cos(b), r1 * std::sin(b), z1};
            if (r0 > 0)
                result.push_back({p, q, t});
            if (r1 > 0)
                result.push_back({p, t, s});
        }
    }
    return result;
}
} // namespace rgn_editor
