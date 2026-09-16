#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <algorithm>
#include <cmath>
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

/// Shared polyline direction, curvature and speed envelope. Clearance is supplied by the backend;
/// an adapter without a clearance oracle must opt out rather than treat unknown space as blocked.
/// The explicit epsilon preserves each backend's established numerical threshold.
inline void annotatePointMotion(Path& path,
                                std::size_t index,
                                const QueryOptions& options,
                                float epsilon,
                                bool useClearance = true) noexcept {
    auto& point = path.points[index];
    const auto [previous, next, incoming, outgoing, direction] = pointGeometry(path, index);
    point.direction = direction;
    point.curvature = 0;
    if (index > 0 && index + 1 < path.points.size()) {
        const float averageLength =
            .5F * (distance(previous, point.position) + distance(point.position, next));
        if (averageLength > epsilon)
            point.curvature =
                std::acos(std::clamp(dot(incoming, outgoing), -1.F, 1.F)) / averageLength;
    }
    float speed = options.trajectory.maximumSpeed;
    if (point.curvature > epsilon)
        speed = std::min(
            speed, std::sqrt(options.trajectory.maximumLateralAcceleration / point.curvature));
    if (useClearance && options.traversal.preferredClearance > options.traversal.agentRadius) {
        const float desiredRoom =
            options.traversal.preferredClearance - options.traversal.agentRadius;
        const float availableRoom = std::max(0.F, point.clearance - options.traversal.agentRadius);
        speed *= std::clamp(availableRoom / desiredRoom, .1F, 1.F);
    }
    point.recommendedSpeed = speed;
}
} // namespace beyond_the_stars::path_detail
