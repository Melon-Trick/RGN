#pragma once
#include <beyond_the_stars/motion/constraints/velocity_projection.h>

#include <algorithm>
#include <cmath>
namespace beyond_the_stars::motion_detail::projection_detail {
struct D3 {
    double x{}, y{}, z{};
    explicit D3(Vec3 v)
        : x(static_cast<double>(v.x)), y(static_cast<double>(v.y)), z(static_cast<double>(v.z)) {}
    D3() = default;
    D3(double a, double b, double c) : x(a), y(b), z(c) {}
    D3 operator+(D3 v) const {
        return {x + v.x, y + v.y, z + v.z};
    }
    D3 operator-(D3 v) const {
        return {x - v.x, y - v.y, z - v.z};
    }
    D3 operator*(double v) const {
        return {x * v, y * v, z * v};
    }
    double dot(D3 v) const {
        return x * v.x + y * v.y + z * v.z;
    }
    double length() const {
        return std::hypot(x, y, z);
    }
    Vec3 value() const {
        return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
    }
};

using ProjectionFunction = VelocityProjectionResult (*)(Vec3,
                                                        std::span<const VelocityBall>,
                                                        std::span<const VelocityHalfSpace>,
                                                        const VelocityProjectionSettings&);
VelocityProjectionResult dykstra(Vec3,
                                 std::span<const VelocityBall>,
                                 std::span<const VelocityHalfSpace>,
                                 const VelocityProjectionSettings&);
VelocityProjectionResult alternatingPairs(Vec3,
                                          std::span<const VelocityBall>,
                                          std::span<const VelocityHalfSpace>,
                                          const VelocityProjectionSettings&);
inline D3 projectBall(D3 value, const VelocityBall& ball, double margin) {
    const auto delta = value - D3(ball.center);
    const auto radius = std::max(0., ball.radius - margin);
    const auto length = delta.length();
    return length > radius ? D3(ball.center) + delta * (radius / length) : value;
}
inline double planeMinimum(const VelocityHalfSpace& p, double margin) {
    return p.minimum + (p.tighten ? margin * D3(p.normal).length() : 0.);
}
inline D3 projectPlane(D3 value, const VelocityHalfSpace& p, double margin) {
    const D3 n(p.normal);
    const auto miss = planeMinimum(p, margin) - n.dot(value);
    return miss > 0 ? value + n * (miss / n.dot(n)) : value;
}
} // namespace beyond_the_stars::motion_detail::projection_detail
