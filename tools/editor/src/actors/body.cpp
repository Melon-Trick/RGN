#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <bts_editor/actors/body.h>
#include <bts_editor/geometry/scene_object.h>

namespace bts_editor {
using namespace beyond_the_stars;
NavigationShape actorCollisionShape(BodyKind kind, float radius, float height) {
    if (kind == BodyKind::box)
        return NavigationShape::orientedBox({radius, radius, height * .5F});
    if (kind == BodyKind::capsule)
        return NavigationShape::capsule(radius, std::max(0.F, height * .5F - radius));
    throw std::runtime_error("Forme corporelle invalide");
}
float bodyClearanceRadius(BodyKind kind, float radius, float height, bool ground) {
    if (ground)
        return kind == BodyKind::box ? std::hypot(radius, radius) : radius;
    // Conservatively enclose a Volume body's geometry around its feet anchor.
    return actorCollisionShape(kind, radius, height).boundingRadius() + height * .5F;
}
Aabb actorBounds(Vec3 feet, float radius, float height) {
    return {feet + Vec3{-radius, -radius, 0}, feet + Vec3{radius, radius, height}};
}
float reservationBodyRadius(BodyKind kind, float radius, float height, float navigationRadius) {
    return std::max(navigationRadius, actorCollisionShape(kind, radius, height).boundingRadius());
}
std::vector<Triangle> actorBodyGeometry(BodyKind kind, Vec3 feet, float radius, float height) {
    if (!feet.finite() || !std::isfinite(radius) || radius <= 0 || !std::isfinite(height)
        || height <= 0)
        throw std::runtime_error("Corps invalide");
    if (kind == BodyKind::box) {
        auto object = makeObject(ObjectKind::box, feet);
        object.transform[0] = 2 * radius;
        object.transform[5] = 2 * radius;
        object.transform[10] = height;
        return objectGeometry(object);
    }
    if (kind != BodyKind::capsule)
        throw std::runtime_error("Forme corporelle invalide");
    std::array<std::pair<float, float>, 14> rings{};
    const float cap = std::min(radius, height * .5F);
    for (std::size_t side = 0; side < 2; ++side)
        for (std::size_t j = 0; j <= 6; ++j) {
            const float angle =
                math::pi * static_cast<float>(j) / 12 - (side == 0 ? math::pi * .5F : 0);
            const bool pole = (side == 0 && j == 0) || (side == 1 && j == 6);
            rings[side * 7 + j] = {pole ? 0.F : radius * std::cos(angle),
                                   (side == 0 ? cap : height - cap) + cap * std::sin(angle)};
        }
    std::vector<Triangle> result;
    for (std::size_t ring = 1; ring < rings.size(); ++ring) {
        const auto [r0, z0] = rings[ring - 1];
        const auto [r1, z1] = rings[ring];
        if (r0 == r1 && z0 == z1)
            continue;
        for (int segment = 0; segment < 16; ++segment) {
            const float a = math::tau * static_cast<float>(segment) / 16,
                        b = math::tau * static_cast<float>(segment + 1) / 16;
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
} // namespace bts_editor
