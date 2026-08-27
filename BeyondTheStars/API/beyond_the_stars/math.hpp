#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>

namespace beyond_the_stars {

struct Vec3 {
    float x{};
    float y{};
    float z{};

    [[nodiscard]] bool finite() const noexcept;
    [[nodiscard]] float lengthSquared() const noexcept;
    [[nodiscard]] float length() const noexcept;
    [[nodiscard]] Vec3 normalized(float epsilon = 1.0e-6F) const noexcept;

    constexpr Vec3 operator+() const noexcept { return *this; }
    constexpr Vec3 operator-() const noexcept { return {-x, -y, -z}; }
    constexpr Vec3& operator+=(Vec3 rhs) noexcept { x += rhs.x; y += rhs.y; z += rhs.z; return *this; }
    constexpr Vec3& operator-=(Vec3 rhs) noexcept { x -= rhs.x; y -= rhs.y; z -= rhs.z; return *this; }
    constexpr Vec3& operator*=(float scalar) noexcept { x *= scalar; y *= scalar; z *= scalar; return *this; }
    constexpr Vec3& operator/=(float scalar) noexcept { x /= scalar; y /= scalar; z /= scalar; return *this; }
    constexpr bool operator==(const Vec3&) const noexcept = default;
};

constexpr Vec3 operator+(Vec3 lhs, Vec3 rhs) noexcept { return lhs += rhs; }
constexpr Vec3 operator-(Vec3 lhs, Vec3 rhs) noexcept { return lhs -= rhs; }
constexpr Vec3 operator*(Vec3 value, float scalar) noexcept { return value *= scalar; }
constexpr Vec3 operator*(float scalar, Vec3 value) noexcept { return value *= scalar; }
constexpr Vec3 operator/(Vec3 value, float scalar) noexcept { return value /= scalar; }
constexpr Vec3 multiply(Vec3 lhs, Vec3 rhs) noexcept { return {lhs.x * rhs.x, lhs.y * rhs.y, lhs.z * rhs.z}; }
constexpr float dot(Vec3 lhs, Vec3 rhs) noexcept { return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z; }
constexpr Vec3 cross(Vec3 lhs, Vec3 rhs) noexcept {
    return {lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x};
}
[[nodiscard]] float distance(Vec3 lhs, Vec3 rhs) noexcept;
[[nodiscard]] float distanceSquared(Vec3 lhs, Vec3 rhs) noexcept;
[[nodiscard]] Vec3 lerp(Vec3 lhs, Vec3 rhs, float t) noexcept;

struct Int3 {
    std::int32_t x{};
    std::int32_t y{};
    std::int32_t z{};
    constexpr bool operator==(const Int3&) const noexcept = default;
    constexpr Int3 operator+(Int3 rhs) const noexcept { return {x + rhs.x, y + rhs.y, z + rhs.z}; }
    constexpr Int3 operator-(Int3 rhs) const noexcept { return {x - rhs.x, y - rhs.y, z - rhs.z}; }
};

struct Int3Hash {
    [[nodiscard]] std::size_t operator()(Int3 value) const noexcept;
};

struct Aabb {
    Vec3 min{};
    Vec3 max{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] Vec3 center() const noexcept { return (min + max) * 0.5F; }
    [[nodiscard]] Vec3 size() const noexcept { return max - min; }
    [[nodiscard]] Vec3 extent() const noexcept { return size() * 0.5F; }
    [[nodiscard]] bool contains(Vec3 point, float epsilon = 0.0F) const noexcept;
    [[nodiscard]] bool intersects(const Aabb& other, float epsilon = 0.0F) const noexcept;
    [[nodiscard]] Aabb expanded(float amount) const noexcept;
    [[nodiscard]] Vec3 closestPoint(Vec3 point) const noexcept;
};

struct Triangle {
    Vec3 a{};
    Vec3 b{};
    Vec3 c{};
    [[nodiscard]] Aabb bounds() const noexcept;
    [[nodiscard]] Vec3 normal() const noexcept;
};

struct SegmentAabbIntersection {
    bool hit{};
    float entry{};
    float exit{};
};

[[nodiscard]] SegmentAabbIntersection intersectSegmentAabb(Vec3 start, Vec3 end, const Aabb& box) noexcept;
[[nodiscard]] bool intersects(const Triangle& triangle, const Aabb& box) noexcept;

} // namespace beyond_the_stars
