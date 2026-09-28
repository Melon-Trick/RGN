#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/foundation/planar_orientation.h>
#include <beyond_the_stars/navigation/ground/ground_surface_rounding.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <ground_query_mesh.h>
#include <ground_query_status.h>
#include <limits>

namespace beyond_the_stars::ground::detail {
namespace {
using foundation_detail::signedAreaXY;
bool contains(const std::array<Vec3, 3>& triangle, Vec3 point) {
    const auto area = signedAreaXY(triangle[0], triangle[1], triangle[2]);
    if (area == 0)
        return false;
    for (std::size_t i = 0; i < 3; ++i)
        if (signedAreaXY(triangle[i], triangle[(i + 1) % 3], point) * (area > 0 ? 1 : -1) < 0)
            return false;
    return true;
}
} // namespace
bool roundSurfacePoint(const btsGroundQueryNavMesh& mesh,
                       btsGroundQueryPolyRef reference,
                       Vec3& point) {
    const btsGroundQueryMeshTile* tile{};
    const btsGroundQueryPoly* polygon{};
    if (btsGroundQueryStatusFailed(mesh.getTileAndPolyByRef(reference, &tile, &polygon)))
        return false;
    if (polygon->getType() != BTS_GROUND_QUERY_POLYTYPE_GROUND)
        return false;
    const auto& detail = tile->detailMeshes[polygon - tile->polys];
    const auto supported = [&](Vec3 p, float& height) {
        for (unsigned i = 0; i < detail.triCount; ++i) {
            const auto* indices =
                &tile->detailTris[(static_cast<std::size_t>(detail.triBase) + i) * 4];
            std::array<Vec3, 3> triangle;
            for (std::size_t j = 0; j < 3; ++j) {
                const auto* v =
                    indices[j] < polygon->vertCount
                        ? &tile->verts[static_cast<std::size_t>(polygon->verts[indices[j]]) * 3]
                        : &tile->detailVerts[(static_cast<std::size_t>(detail.vertBase) + indices[j]
                                              - polygon->vertCount)
                                             * 3];
                triangle[j] = {v[0], v[2], v[1]};
            }
            if (contains(triangle, p)) {
                const auto& a = triangle[0];
                const auto& b = triangle[1];
                const auto& c = triangle[2];
                const double area = signedAreaXY(a, b, c);
                const double u = signedAreaXY(a, p, c) / area;
                const double v = signedAreaXY(a, b, p) / area;
                height =
                    static_cast<float>(static_cast<double>(a.z)
                                       + u * (static_cast<double>(b.z) - static_cast<double>(a.z))
                                       + v * (static_cast<double>(c.z) - static_cast<double>(a.z)));
                return true;
            }
        }
        return false;
    };
    // Projection may already have rounded XY onto the triangle while retaining the height
    // interpolated on an adjacent edge. Certify Z at the final float coordinates as well.
    if (supported(point, point.z))
        return true;
    const auto original = point;
    for (int radius = 1; radius <= 4; ++radius) {
        const auto shifted = [&](float value, int sign) {
            for (int i = 0; i < radius && sign != 0; ++i)
                value = std::nextafter(value,
                                       sign < 0 ? -std::numeric_limits<float>::infinity()
                                                : std::numeric_limits<float>::infinity());
            return value;
        };
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y) {
                Vec3 candidate{shifted(original.x, x), shifted(original.y, y), original.z};
                if (supported(candidate, candidate.z)) {
                    point = candidate;
                    return true;
                }
            }
    }
    return false;
}
} // namespace beyond_the_stars::ground::detail
