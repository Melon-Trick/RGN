#include <beyond_the_stars/navigation/foundation/navigation_shape.h>

#include <algorithm>
#include <cmath>

namespace beyond_the_stars {
namespace {

constexpr float orientationEpsilon = 1.0e-4F;

Vec3 normalizedOr(Vec3 value, Vec3 fallback) noexcept {
    const Vec3 normalized = value.normalized();
    return normalized.lengthSquared() > 0.5F ? normalized : fallback;
}

} // namespace

NavigationShape NavigationShape::sphere(float selectedRadius) noexcept {
    NavigationShape result;
    result.type = NavigationShapeType::sphere;
    result.radius = selectedRadius;
    result.halfHeight = 0.0F;
    result.halfExtents = {selectedRadius, selectedRadius, selectedRadius};
    return result;
}

NavigationShape NavigationShape::capsule(
    float selectedRadius, float selectedHalfHeight, Vec3 axis) noexcept {
    NavigationShape result;
    result.type = NavigationShapeType::capsule;
    result.radius = selectedRadius;
    result.halfHeight = selectedHalfHeight;
    result.up = normalizedOr(axis, {0.0F, 0.0F, 1.0F});
    result.forward = normalizedOr(
        cross(result.up, {0.0F, 1.0F, 0.0F}),
        {1.0F, 0.0F, 0.0F});
    result.halfExtents = {
        selectedRadius, selectedRadius,
        selectedRadius + selectedHalfHeight};
    return result;
}

NavigationShape NavigationShape::orientedBox(
    Vec3 selectedHalfExtents, Vec3 selectedForward, Vec3 selectedUp) noexcept {
    NavigationShape result;
    result.type = NavigationShapeType::orientedBox;
    result.radius = 0.0F;
    result.halfHeight = 0.0F;
    result.halfExtents = selectedHalfExtents;
    result.forward = normalizedOr(selectedForward, {1.0F, 0.0F, 0.0F});
    const Vec3 orthogonalUp = selectedUp -
        result.forward * dot(selectedUp, result.forward);
    result.up = normalizedOr(orthogonalUp, {0.0F, 0.0F, 1.0F});
    if (std::abs(dot(result.forward, result.up)) > orientationEpsilon)
        result.up = normalizedOr(
            cross(cross(result.forward, {0.0F, 1.0F, 0.0F}),
                  result.forward),
            {0.0F, 0.0F, 1.0F});
    return result;
}

bool NavigationShape::valid() const noexcept {
    if (!std::isfinite(radius) || radius < 0.0F ||
        !std::isfinite(halfHeight) || halfHeight < 0.0F ||
        !halfExtents.finite() || !forward.finite() || !up.finite() ||
        forward.lengthSquared() < 0.5F || up.lengthSquared() < 0.5F ||
        std::abs(dot(forward.normalized(), up.normalized())) >
            orientationEpsilon)
        return false;
    switch (type) {
    case NavigationShapeType::sphere:
        return radius > 0.0F;
    case NavigationShapeType::capsule:
        return radius > 0.0F;
    case NavigationShapeType::orientedBox:
        return halfExtents.x > 0.0F && halfExtents.y > 0.0F &&
               halfExtents.z > 0.0F;
    }
    return false;
}

float NavigationShape::boundingRadius() const noexcept {
    if (!valid()) return 0.0F;
    switch (type) {
    case NavigationShapeType::sphere: return radius;
    case NavigationShapeType::capsule: return radius + halfHeight;
    case NavigationShapeType::orientedBox: return halfExtents.length();
    }
    return 0.0F;
}

float NavigationShape::supportRadius(Vec3 direction) const noexcept {
    if (!valid()) return 0.0F;
    direction = direction.normalized();
    if (direction.lengthSquared() < 0.5F) return boundingRadius();
    if (type == NavigationShapeType::sphere) return radius;
    if (type == NavigationShapeType::capsule)
        return radius + halfHeight * std::abs(dot(direction, up.normalized()));
    const Vec3 localForward = forward.normalized();
    const Vec3 localUp = up.normalized();
    const Vec3 localRight = cross(localUp, localForward).normalized();
    return std::abs(dot(direction, localForward)) * halfExtents.x +
           std::abs(dot(direction, localRight)) * halfExtents.y +
           std::abs(dot(direction, localUp)) * halfExtents.z;
}

} // namespace beyond_the_stars
