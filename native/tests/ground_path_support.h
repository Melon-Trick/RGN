#pragma once

#include <beyond_the_stars/planning/core/navigation_path.h>

#include <cmath>
#include <cstddef>

namespace ground_test {

// Independent interpolation on the detailed triangles retained for this point's range.
// Tests discrete samples only, not the intervening chords or a swept body.
inline bool supportedPathPoint(const beyond_the_stars::Path& path, std::size_t index) {
    using beyond_the_stars::Vec3;
    if (index >= path.points.size() || !path.points[index].position.finite())
        return false;
    const Vec3 point = path.points[index].position;
    const auto cross = [](Vec3 a, Vec3 b) {
        return static_cast<double>(a.x) * static_cast<double>(b.y)
               - static_cast<double>(a.y) * static_cast<double>(b.x);
    };
    for (const auto& span : path.topology) {
        if (!span.geometry.valid() || span.firstPathPoint > index || span.lastPathPoint < index
            || span.lastPathPoint >= path.points.size())
            continue;
        const auto& vertices = span.geometry.snapshot->vertices;
        for (const auto& triangle : span.geometry.triangles()) {
            const Vec3 a = vertices[triangle[0]];
            const Vec3 ab = vertices[triangle[1]] - a;
            const Vec3 ac = vertices[triangle[2]] - a;
            const Vec3 ap = point - a;
            const double determinant = cross(ab, ac);
            if (determinant == 0)
                continue;
            const double u = cross(ap, ac) / determinant;
            const double v = cross(ab, ap) / determinant;
            const double height = static_cast<double>(a.z) + u * static_cast<double>(ab.z)
                                  + v * static_cast<double>(ac.z);
            // Float-coordinate allowances, unchanged from the original origin check.
            if (u >= -1.0e-5 && v >= -1.0e-5 && u + v <= 1.0 + 1.0e-5
                && std::abs(height - static_cast<double>(point.z)) <= 1.0e-3)
                return true;
        }
    }
    return false;
}

inline std::size_t unsupportedPathPoints(const beyond_the_stars::Path& path) {
    std::size_t count{};
    for (std::size_t index = 0; index < path.points.size(); ++index)
        count += static_cast<std::size_t>(!supportedPathPoint(path, index));
    return count;
}

} // namespace ground_test
