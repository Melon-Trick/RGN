#include <beyond_the_stars/math.hpp>

namespace beyond_the_stars {

bool Vec3::finite() const noexcept { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
float Vec3::lengthSquared() const noexcept { return dot(*this, *this); }
float Vec3::length() const noexcept { return std::sqrt(lengthSquared()); }
Vec3 Vec3::normalized(float epsilon) const noexcept {
    const float magnitude = length();
    return magnitude > epsilon ? *this / magnitude : Vec3{};
}
float distance(Vec3 lhs, Vec3 rhs) noexcept { return (lhs - rhs).length(); }
float distanceSquared(Vec3 lhs, Vec3 rhs) noexcept { return (lhs - rhs).lengthSquared(); }
Vec3 lerp(Vec3 lhs, Vec3 rhs, float t) noexcept { return lhs + (rhs - lhs) * t; }

std::size_t Int3Hash::operator()(Int3 value) const noexcept {
    const auto mix = [](std::uint64_t x) {
        x ^= x >> 30U; x *= 0xbf58476d1ce4e5b9ULL;
        x ^= x >> 27U; x *= 0x94d049bb133111ebULL;
        return x ^ (x >> 31U);
    };
    const auto x = mix(static_cast<std::uint32_t>(value.x));
    const auto y = mix(static_cast<std::uint32_t>(value.y) + 0x9e3779b9U);
    const auto z = mix(static_cast<std::uint32_t>(value.z) + 0x85ebca6bU);
    return static_cast<std::size_t>(x ^ (y << 1U) ^ (z << 7U));
}

bool Aabb::valid() const noexcept {
    return min.finite() && max.finite() && min.x <= max.x && min.y <= max.y && min.z <= max.z;
}
bool Aabb::contains(Vec3 point, float epsilon) const noexcept {
    return point.x >= min.x - epsilon && point.x <= max.x + epsilon &&
           point.y >= min.y - epsilon && point.y <= max.y + epsilon &&
           point.z >= min.z - epsilon && point.z <= max.z + epsilon;
}
bool Aabb::intersects(const Aabb& other, float epsilon) const noexcept {
    return min.x <= other.max.x + epsilon && max.x + epsilon >= other.min.x &&
           min.y <= other.max.y + epsilon && max.y + epsilon >= other.min.y &&
           min.z <= other.max.z + epsilon && max.z + epsilon >= other.min.z;
}
Aabb Aabb::expanded(float amount) const noexcept {
    const Vec3 delta{amount, amount, amount};
    return {min - delta, max + delta};
}
Vec3 Aabb::closestPoint(Vec3 point) const noexcept {
    return {std::clamp(point.x, min.x, max.x), std::clamp(point.y, min.y, max.y),
            std::clamp(point.z, min.z, max.z)};
}

Aabb Triangle::bounds() const noexcept {
    return {{std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::min({a.z, b.z, c.z})},
            {std::max({a.x, b.x, c.x}), std::max({a.y, b.y, c.y}), std::max({a.z, b.z, c.z})}};
}
Vec3 Triangle::normal() const noexcept { return cross(b - a, c - a).normalized(); }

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
            if (origins[axis] < minima[axis] || origins[axis] > maxima[axis]) return {};
            continue;
        }
        float first = (minima[axis] - origins[axis]) / directions[axis];
        float second = (maxima[axis] - origins[axis]) / directions[axis];
        if (first > second) std::swap(first, second);
        entry = std::max(entry, first);
        exit = std::min(exit, second);
        if (entry > exit) return {};
    }
    return {true, entry, exit};
}

bool intersects(const Triangle& triangle, const Aabb& box) noexcept {
    if (!triangle.bounds().intersects(box)) return false;
    const Vec3 center = box.center();
    const Vec3 extent = box.extent();
    const std::array<Vec3, 3> vertices{triangle.a - center, triangle.b - center, triangle.c - center};
    const std::array<Vec3, 3> edges{vertices[1] - vertices[0], vertices[2] - vertices[1], vertices[0] - vertices[2]};

    const auto separated = [&](Vec3 axis) {
        if (axis.lengthSquared() < 1.0e-12F) return false;
        const float p0 = dot(vertices[0], axis);
        const float p1 = dot(vertices[1], axis);
        const float p2 = dot(vertices[2], axis);
        const float radius = extent.x * std::abs(axis.x) + extent.y * std::abs(axis.y) + extent.z * std::abs(axis.z);
        return std::min({p0, p1, p2}) > radius || std::max({p0, p1, p2}) < -radius;
    };

    if (separated({1.0F, 0.0F, 0.0F}) || separated({0.0F, 1.0F, 0.0F}) ||
        separated({0.0F, 0.0F, 1.0F}) || separated(cross(edges[0], edges[1]))) return false;
    constexpr std::array<Vec3, 3> axes{{{1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}}};
    for (const Vec3 edge : edges) for (const Vec3 axis : axes) if (separated(cross(edge, axis))) return false;
    return true;
}

} // namespace beyond_the_stars
