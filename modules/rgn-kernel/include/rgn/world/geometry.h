// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <optional>

namespace rgn {
// Coordinates use the frame and units declared by their owning world/query.
// Arithmetic has double's representational limits; no clamping or tolerances.
struct Vec3 {
    double x{}, y{}, z{};
    [[nodiscard]] bool finite() const noexcept;
    [[nodiscard]] double length() const noexcept;
    // No direction exists for zero or non-finite input. Uses scaling, so a
    // representable direction does not require a representable original length.
    [[nodiscard]] std::optional<Vec3> unit() const noexcept;
    friend constexpr bool operator==(Vec3, Vec3) = default;
};
[[nodiscard]] constexpr Vec3 operator+(Vec3 a, Vec3 b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
[[nodiscard]] constexpr Vec3 operator-(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] constexpr Vec3 operator*(Vec3 a, double scale) noexcept {
    return {a.x * scale, a.y * scale, a.z * scale};
}
[[nodiscard]] constexpr Vec3 operator/(Vec3 a, double scale) noexcept {
    return {a.x / scale, a.y / scale, a.z / scale};
}
[[nodiscard]] constexpr double dot(Vec3 a, Vec3 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
[[nodiscard]] constexpr Vec3 cross(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

struct Triangle {
    Vec3 a, b, c;
};
enum class PointRelation {
    inside,
    outside,
    invalid
};

// Always finite and ordered. Degenerate boxes are allowed as envelopes; this
// does not certify a solid, triangle area, collision-free motion or a nav region.
// Queries include touching boundaries. All operations are allocation-free.
class Aabb {
public:
    [[nodiscard]] static std::optional<Aabb> fromCorners(Vec3 minimum, Vec3 maximum) noexcept;
    [[nodiscard]] static std::optional<Aabb> fromTriangle(const Triangle& triangle) noexcept;
    [[nodiscard]] Vec3 minimum() const noexcept {
        return minimum_;
    }
    [[nodiscard]] Vec3 maximum() const noexcept {
        return maximum_;
    }
    [[nodiscard]] Vec3 center() const noexcept;
    [[nodiscard]] PointRelation classify(Vec3 point) const noexcept;
    [[nodiscard]] bool overlaps(const Aabb& other) const noexcept;
    [[nodiscard]] Aabb merged(const Aabb& other) const noexcept;

private:
    Aabb(Vec3 minimum, Vec3 maximum) noexcept : minimum_(minimum), maximum_(maximum) {}
    Vec3 minimum_, maximum_;
};
} // namespace rgn
