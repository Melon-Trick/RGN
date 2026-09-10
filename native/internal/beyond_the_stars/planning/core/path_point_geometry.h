#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <cstddef>
namespace beyond_the_stars::path_detail {
struct PointGeometry {
    Vec3 previous, next, incoming, outgoing, direction;
};
// Requires index < points.size(); repeated endpoints intentionally retain zero directions.
inline PointGeometry pointGeometry(const Path& path, std::size_t index) noexcept {
    const Vec3 position = path.points[index].position;
    const Vec3 previous = index == 0 ? position : path.points[index - 1].position;
    const Vec3 next = index + 1 == path.points.size() ? position : path.points[index + 1].position;
    const Vec3 incoming = (position - previous).normalized();
    const Vec3 outgoing = (next - position).normalized();
    return {
        previous, next, incoming, outgoing, index + 1 < path.points.size() ? outgoing : incoming};
}
} // namespace beyond_the_stars::path_detail
