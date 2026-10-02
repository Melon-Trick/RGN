#pragma once

#include <rgn/navigation/surface/surface_graph.h>

namespace rgn::surface_detail {

[[nodiscard]] Vec3 closestPointOnSurfaceTriangle(Vec3 point, const Triangle& triangle) noexcept;
[[nodiscard]] float surfaceNormalAngle(Vec3 first, Vec3 second) noexcept;
[[nodiscard]] SurfaceProjection projectOntoSurface(Vec3 point, const SurfaceGraph& graph) noexcept;
void appendUniqueSurfacePoint(Path& path, Vec3 position);

} // namespace rgn::surface_detail
