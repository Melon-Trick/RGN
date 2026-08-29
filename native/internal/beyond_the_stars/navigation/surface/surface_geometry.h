#pragma once

#include <beyond_the_stars/navigation/surface/surface_graph.h>

namespace beyond_the_stars::surface_detail {

[[nodiscard]] Vec3 closestPointOnSurfaceTriangle(
    Vec3 point, const Triangle& triangle) noexcept;
[[nodiscard]] float surfaceNormalAngle(
    Vec3 first, Vec3 second) noexcept;
[[nodiscard]] SurfaceProjection projectOntoSurface(
    Vec3 point, const SurfaceGraph& graph) noexcept;
void appendUniqueSurfacePoint(Path& path, Vec3 position);

} // namespace beyond_the_stars::surface_detail
