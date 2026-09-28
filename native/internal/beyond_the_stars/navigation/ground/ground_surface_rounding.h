#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <ground_query_mesh.h>

namespace beyond_the_stars::ground::detail {
// Repair only representational XY rounding at a detailed surface boundary.
// Successful points are unchanged; repaired XY coordinates receive the corresponding detailed
// triangle height. No geometric tolerance or floor search is used.
bool roundSurfacePoint(const btsGroundQueryNavMesh& mesh,
                       btsGroundQueryPolyRef reference,
                       Vec3& point);
} // namespace beyond_the_stars::ground::detail
