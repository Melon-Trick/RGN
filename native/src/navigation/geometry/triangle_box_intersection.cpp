#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/geometry/triangle_box_intersection.h>

#include <algorithm>
#include <array>
#include <cstdlib>

namespace beyond_the_stars::geometry_detail {

bool intersects(const Triangle& triangle, const Aabb& box) noexcept {
    if (!triangle.bounds().intersects(box))
        return false;
    const Vec3 center = box.center();
    const Vec3 extent = box.extent();
    const std::array<Vec3, 3> vertices{
        triangle.a - center, triangle.b - center, triangle.c - center};
    const std::array<Vec3, 3> edges{
        vertices[1] - vertices[0], vertices[2] - vertices[1], vertices[0] - vertices[2]};

    const auto separated = [&](Vec3 axis) {
        if (axis.lengthSquared() < 1.0e-12F)
            return false;
        const float p0 = dot(vertices[0], axis);
        const float p1 = dot(vertices[1], axis);
        const float p2 = dot(vertices[2], axis);
        const float radius =
            extent.x * std::abs(axis.x) + extent.y * std::abs(axis.y) + extent.z * std::abs(axis.z);
        return std::min({p0, p1, p2}) > radius || std::max({p0, p1, p2}) < -radius;
    };

    if (separated({1.0F, 0.0F, 0.0F}) || separated({0.0F, 1.0F, 0.0F})
        || separated({0.0F, 0.0F, 1.0F}) || separated(cross(edges[0], edges[1])))
        return false;
    constexpr std::array<Vec3, 3> axes{
        {{1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}}};
    for (const Vec3 edge : edges)
        for (const Vec3 axis : axes)
            if (separated(cross(edge, axis)))
                return false;
    return true;
}

} // namespace beyond_the_stars::geometry_detail
