// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/world/geometry.h>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace rgn {
bool Vec3::finite() const noexcept {
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
}
double Vec3::length() const noexcept {
    return std::hypot(x, y, z);
}
std::optional<Vec3> Vec3::unit() const noexcept {
    if (!finite())
        return std::nullopt;
    const auto scale = std::max({std::abs(x), std::abs(y), std::abs(z)});
    if (scale == 0)
        return std::nullopt;
    const auto scaled = *this / scale;
    return scaled / scaled.length();
}
std::optional<Aabb> Aabb::fromCorners(Vec3 minimum, Vec3 maximum) noexcept {
    if (!minimum.finite() || !maximum.finite() || minimum.x > maximum.x || minimum.y > maximum.y
        || minimum.z > maximum.z)
        return std::nullopt;
    return Aabb(minimum, maximum);
}
std::optional<Aabb> Aabb::fromTriangle(const Triangle& t) noexcept {
    if (!t.a.finite() || !t.b.finite() || !t.c.finite())
        return std::nullopt;
    return Aabb({std::min({t.a.x, t.b.x, t.c.x}),
                 std::min({t.a.y, t.b.y, t.c.y}),
                 std::min({t.a.z, t.b.z, t.c.z})},
                {std::max({t.a.x, t.b.x, t.c.x}),
                 std::max({t.a.y, t.b.y, t.c.y}),
                 std::max({t.a.z, t.b.z, t.c.z})});
}
Vec3 Aabb::center() const noexcept {
    // midpoint avoids overflowing minimum+maximum even for finite valid bounds.
    return {std::midpoint(minimum_.x, maximum_.x),
            std::midpoint(minimum_.y, maximum_.y),
            std::midpoint(minimum_.z, maximum_.z)};
}
PointRelation Aabb::classify(Vec3 p) const noexcept {
    if (!p.finite())
        return PointRelation::invalid;
    if (p.x < minimum_.x || p.x > maximum_.x || p.y < minimum_.y || p.y > maximum_.y
        || p.z < minimum_.z || p.z > maximum_.z)
        return PointRelation::outside;
    return PointRelation::inside;
}
bool Aabb::overlaps(const Aabb& other) const noexcept {
    return minimum_.x <= other.maximum_.x && maximum_.x >= other.minimum_.x
           && minimum_.y <= other.maximum_.y && maximum_.y >= other.minimum_.y
           && minimum_.z <= other.maximum_.z && maximum_.z >= other.minimum_.z;
}
Aabb Aabb::merged(const Aabb& other) const noexcept {
    return Aabb({std::min(minimum_.x, other.minimum_.x),
                 std::min(minimum_.y, other.minimum_.y),
                 std::min(minimum_.z, other.minimum_.z)},
                {std::max(maximum_.x, other.maximum_.x),
                 std::max(maximum_.y, other.maximum_.y),
                 std::max(maximum_.z, other.maximum_.z)});
}
} // namespace rgn
