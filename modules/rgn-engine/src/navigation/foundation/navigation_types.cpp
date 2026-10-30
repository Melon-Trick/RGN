#include <rgn/framework/hashing/hash_mix.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <utility>

namespace rgn {
namespace {
/// Finite binary32 components fit a binary64 Euclidean norm even when their
/// binary32 squares underflow/overflow. This pure value helper owns only the
/// range-stable calculation, never a navigation tolerance or physical policy.
/// For D=3: O(D) time, O(1) auxiliary/retained storage, no allocation, callback,
/// publication or reclamation. libm costs remain separate; no CPU gain claimed.
double widenedMagnitude(Vec3 value) noexcept {
    return std::hypot(double(value.x), double(value.y), double(value.z));
}
} // namespace

bool Vec3::finite() const noexcept {
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
}
float Vec3::lengthSquared() const noexcept {
    return dot(*this, *this);
}
float Vec3::length() const noexcept {
    const float squared = lengthSquared();
    // Preserve the ordinary normal-square result bit for bit. Only the fragile
    // finite range uses a widened norm; a nonzero direction must not become zero
    // merely because its square is unrepresentable. Nonfinite inputs retain the
    // existing IEEE sqrt behavior. A genuinely unrepresentable float norm is inf.
    if (std::isnormal(squared) || !finite())
        return std::sqrt(squared);
    return static_cast<float>(widenedMagnitude(*this));
}
Vec3 Vec3::normalized(float epsilon) const noexcept {
    const float squared = lengthSquared();
    if (std::isnormal(squared) || !finite()) {
        const float magnitude = std::sqrt(squared);
        return magnitude > epsilon ? *this / magnitude : Vec3{};
    }
    const double magnitude = widenedMagnitude(*this);
    // Compare the public float magnitude with the unchanged caller epsilon, but
    // divide before narrowing: subnormal rounding and an overflowing float norm
    // must not destroy a finite vector's direction. O(D) time/O(1) storage as
    // above; the ordinary path keeps its original operations and output bits.
    if (!(static_cast<float>(magnitude) > epsilon))
        return {};
    return {static_cast<float>(double(x) / magnitude),
            static_cast<float>(double(y) / magnitude),
            static_cast<float>(double(z) / magnitude)};
}
float distance(Vec3 lhs, Vec3 rhs) noexcept {
    return (lhs - rhs).length();
}
float distanceSquared(Vec3 lhs, Vec3 rhs) noexcept {
    return (lhs - rhs).lengthSquared();
}
Vec3 lerp(Vec3 lhs, Vec3 rhs, float t) noexcept {
    return lhs + (rhs - lhs) * t;
}

std::size_t Int3Hash::operator()(Int3 value) const noexcept {
    const auto x = foundation_detail::mixHash64(static_cast<std::uint32_t>(value.x));
    const auto y = foundation_detail::mixHash64(static_cast<std::uint32_t>(value.y) + 0x9e3779b9U);
    const auto z = foundation_detail::mixHash64(static_cast<std::uint32_t>(value.z) + 0x85ebca6bU);
    return static_cast<std::size_t>(x ^ (y << 1U) ^ (z << 7U));
}

bool Aabb::valid() const noexcept {
    return min.finite() && max.finite() && min.x <= max.x && min.y <= max.y && min.z <= max.z;
}
bool Aabb::contains(Vec3 point, float epsilon) const noexcept {
    return point.x >= min.x - epsilon && point.x <= max.x + epsilon && point.y >= min.y - epsilon
           && point.y <= max.y + epsilon && point.z >= min.z - epsilon
           && point.z <= max.z + epsilon;
}
bool Aabb::intersects(const Aabb& other, float epsilon) const noexcept {
    return min.x <= other.max.x + epsilon && max.x + epsilon >= other.min.x
           && min.y <= other.max.y + epsilon && max.y + epsilon >= other.min.y
           && min.z <= other.max.z + epsilon && max.z + epsilon >= other.min.z;
}
Aabb Aabb::expanded(float amount) const noexcept {
    const Vec3 delta{amount, amount, amount};
    return {min - delta, max + delta};
}
Aabb Aabb::merged(const Aabb& other) const noexcept {
    return {
        {std::min(min.x, other.min.x), std::min(min.y, other.min.y), std::min(min.z, other.min.z)},
        {std::max(max.x, other.max.x), std::max(max.y, other.max.y), std::max(max.z, other.max.z)}};
}
Vec3 Aabb::closestPoint(Vec3 point) const noexcept {
    return {std::clamp(point.x, min.x, max.x),
            std::clamp(point.y, min.y, max.y),
            std::clamp(point.z, min.z, max.z)};
}

Aabb Triangle::bounds() const noexcept {
    return {{std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::min({a.z, b.z, c.z})},
            {std::max({a.x, b.x, c.x}), std::max({a.y, b.y, c.y}), std::max({a.z, b.z, c.z})}};
}
Vec3 Triangle::normal() const noexcept {
    return cross(b - a, c - a).normalized();
}

SegmentAabbIntersection intersectSegmentAabb(Vec3 start, Vec3 end, const Aabb& box) noexcept {
    float entry = 0.0F;
    float exit = 1.0F;
    const Vec3 direction = end - start;
    const std::array<float, 3> origins{start.x, start.y, start.z};
    const std::array<float, 3> directions{direction.x, direction.y, direction.z};
    const std::array<float, 3> minima{box.min.x, box.min.y, box.min.z};
    const std::array<float, 3> maxima{box.max.x, box.max.y, box.max.z};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (std::abs(directions[axis]) < 1.0e-8F) {
            if (origins[axis] < minima[axis] || origins[axis] > maxima[axis])
                return {};
            continue;
        }
        float first = (minima[axis] - origins[axis]) / directions[axis];
        float second = (maxima[axis] - origins[axis]) / directions[axis];
        if (first > second)
            std::swap(first, second);
        entry = std::max(entry, first);
        exit = std::min(exit, second);
        if (entry > exit)
            return {};
    }
    return {true, entry, exit};
}

} // namespace rgn
