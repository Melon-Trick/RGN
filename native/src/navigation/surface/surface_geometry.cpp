#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/surface/surface_geometry.h>
#include <beyond_the_stars/navigation/surface/surface_graph.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace beyond_the_stars::surface_detail {

Vec3 closestPointOnSurfaceTriangle(Vec3 point, const Triangle& triangle) noexcept {
    const Vec3 ab = triangle.b - triangle.a;
    const Vec3 ac = triangle.c - triangle.a;
    const Vec3 ap = point - triangle.a;
    const float d1 = dot(ab, ap);
    const float d2 = dot(ac, ap);
    if (d1 <= 0.0F && d2 <= 0.0F)
        return triangle.a;

    const Vec3 bp = point - triangle.b;
    const float d3 = dot(ab, bp);
    const float d4 = dot(ac, bp);
    if (d3 >= 0.0F && d4 <= d3)
        return triangle.b;

    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0F && d1 >= 0.0F && d3 <= 0.0F)
        return triangle.a + ab * (d1 / (d1 - d3));

    const Vec3 cp = point - triangle.c;
    const float d5 = dot(ab, cp);
    const float d6 = dot(ac, cp);
    if (d6 >= 0.0F && d5 <= d6)
        return triangle.c;

    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0F && d2 >= 0.0F && d6 <= 0.0F)
        return triangle.a + ac * (d2 / (d2 - d6));

    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0F && d4 - d3 >= 0.0F && d5 - d6 >= 0.0F) {
        const Vec3 bc = triangle.c - triangle.b;
        return triangle.b + bc * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    }

    const float denominator = 1.0F / (va + vb + vc);
    return triangle.a + ab * (vb * denominator) + ac * (vc * denominator);
}

float surfaceNormalAngle(Vec3 first, Vec3 second) noexcept {
    return std::acos(std::clamp(dot(first, second), -1.0F, 1.0F));
}

SurfaceProjection projectOntoSurface(Vec3 point, const SurfaceGraph& graph) noexcept {
    SurfaceProjection result;
    const float maximumDistanceSquared =
        graph.settings.maximumProjectionDistance * graph.settings.maximumProjectionDistance;
    for (std::size_t index = 0; index < graph.patches.size(); ++index) {
        const SurfacePatch& patch = graph.patches[index];
        if (!patch.enabled)
            continue;
        const Vec3 projected = closestPointOnSurfaceTriangle(point, patch.triangle);
        const float candidate = distanceSquared(point, projected);
        if (candidate <= maximumDistanceSquared && candidate < result.distanceSquared) {
            result = {index, projected, candidate};
        }
    }
    return result;
}

void appendUniqueSurfacePoint(Path& path, Vec3 position) {
    // Even a very short step may mark a fold: proximity is not evidence of coplanarity.
    if (path.points.empty() || path.points.back().position != position) {
        path.points.push_back({position, 0, {}});
    }
}

} // namespace beyond_the_stars::surface_detail
