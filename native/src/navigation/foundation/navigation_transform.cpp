#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace beyond_the_stars {
namespace {

Vec3 rotateAroundAxis(Vec3 value, Vec3 axis, float angle) noexcept {
    axis = axis.normalized();
    if (axis.lengthSquared() < 0.5F || std::abs(angle) < 1.0e-8F)
        return value;
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    return value * cosine + cross(axis, value) * sine + axis * dot(axis, value) * (1.0F - cosine);
}

} // namespace

bool NavigationTransform::valid() const noexcept {
    if (!translation.finite() || !forward.finite() || !up.finite())
        return false;
    const Vec3 normalizedForward = forward.normalized();
    const Vec3 normalizedUp = up.normalized();
    return normalizedForward.lengthSquared() > 0.5F && normalizedUp.lengthSquared() > 0.5F
           && std::abs(dot(normalizedForward, normalizedUp)) < 1.0e-4F;
}

Vec3 NavigationTransform::right() const noexcept {
    return valid() ? cross(up.normalized(), forward.normalized()).normalized() : Vec3{};
}

Vec3 NavigationTransform::transformVector(Vec3 local) const noexcept {
    if (!valid() || !local.finite())
        return {};
    return forward.normalized() * local.x + right() * local.y + up.normalized() * local.z;
}

Vec3 NavigationTransform::inverseTransformVector(Vec3 world) const noexcept {
    if (!valid() || !world.finite())
        return {};
    return {dot(world, forward.normalized()), dot(world, right()), dot(world, up.normalized())};
}

Vec3 NavigationTransform::transformPoint(Vec3 local) const noexcept {
    return translation + transformVector(local);
}

Vec3 NavigationTransform::inverseTransformPoint(Vec3 world) const noexcept {
    return inverseTransformVector(world - translation);
}

Aabb NavigationTransform::transformBounds(const Aabb& local) const noexcept {
    if (!valid() || !local.valid())
        return {};
    const std::array<Vec3, 8> corners{Vec3{local.min.x, local.min.y, local.min.z},
                                      Vec3{local.max.x, local.min.y, local.min.z},
                                      Vec3{local.min.x, local.max.y, local.min.z},
                                      Vec3{local.max.x, local.max.y, local.min.z},
                                      Vec3{local.min.x, local.min.y, local.max.z},
                                      Vec3{local.max.x, local.min.y, local.max.z},
                                      Vec3{local.min.x, local.max.y, local.max.z},
                                      Vec3{local.max.x, local.max.y, local.max.z}};
    Vec3 minimum{std::numeric_limits<float>::infinity(),
                 std::numeric_limits<float>::infinity(),
                 std::numeric_limits<float>::infinity()};
    Vec3 maximum{-minimum.x, -minimum.y, -minimum.z};
    for (const Vec3 corner : corners) {
        const Vec3 world = transformPoint(corner);
        minimum.x = std::min(minimum.x, world.x);
        minimum.y = std::min(minimum.y, world.y);
        minimum.z = std::min(minimum.z, world.z);
        maximum.x = std::max(maximum.x, world.x);
        maximum.y = std::max(maximum.y, world.y);
        maximum.z = std::max(maximum.z, world.z);
    }
    return {minimum, maximum};
}

NavigationTransform NavigationTransform::integrated(Vec3 linearVelocity,
                                                    Vec3 angularVelocity,
                                                    float seconds) const noexcept {
    if (!valid() || !linearVelocity.finite() || !angularVelocity.finite()
        || !std::isfinite(seconds))
        return {};
    NavigationTransform result = *this;
    result.translation += linearVelocity * seconds;
    const float angularSpeed = angularVelocity.length();
    if (angularSpeed > 1.0e-8F) {
        result.forward =
            rotateAroundAxis(forward.normalized(), angularVelocity, angularSpeed * seconds)
                .normalized();
        result.up =
            rotateAroundAxis(up.normalized(), angularVelocity, angularSpeed * seconds).normalized();
    }
    return result;
}

} // namespace beyond_the_stars
