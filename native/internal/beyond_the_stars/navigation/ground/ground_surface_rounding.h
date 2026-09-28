#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <ground_query_mesh.h>

namespace beyond_the_stars::ground::detail {
// Repair only representational XY rounding at a detailed surface boundary.
// Keep supported XY coordinates and recompute their height on the containing detailed triangle;
// repaired XY coordinates receive that same height calculation. No tolerance or floor search.
bool roundSurfacePoint(const btsGroundQueryNavMesh& mesh,
                       btsGroundQueryPolyRef reference,
                       Vec3& point);
} // namespace beyond_the_stars::ground::detail
