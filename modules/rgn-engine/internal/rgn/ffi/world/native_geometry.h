#pragma once
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/surface/surface_navigation_provider.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>
namespace rgn::ffi_detail {
inline std::optional<std::vector<Triangle>> convertTriangles(const RgnTriangle* triangles,
                                                             uint64_t triangle_count) {
    if ((triangle_count != 0 && !triangles)
        || triangle_count > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    std::vector<Triangle> converted;
    converted.reserve(static_cast<std::size_t>(triangle_count));
    for (std::size_t index = 0; index < static_cast<std::size_t>(triangle_count); ++index) {
        Triangle triangle{
            convert(triangles[index].a),
            convert(triangles[index].b),
            convert(triangles[index].c),
        };
        if (!triangle.a.finite() || !triangle.b.finite() || !triangle.c.finite())
            return std::nullopt;
        converted.push_back(triangle);
    }
    return converted;
}

inline std::optional<SurfaceBuildSettings>
convertSurfaceSettings(const RgnSurfaceNavigationSettings* settings) noexcept {
    if (!validStructure(settings, surfaceSettingsSize)
        || settings->maximum_triangles > std::numeric_limits<std::size_t>::max()
        || settings->maximum_edges > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    SurfaceBuildSettings converted;
    converted.maximumProjectionDistance = settings->maximum_projection_distance;
    converted.edgeWeldTolerance = settings->edge_weld_tolerance;
    converted.maximumNormalAngleDegrees = settings->maximum_normal_angle_degrees;
    converted.normalChangeCost = settings->normal_change_cost;
    converted.maximumTriangles = static_cast<std::size_t>(settings->maximum_triangles);
    converted.maximumEdges = static_cast<std::size_t>(settings->maximum_edges);
    return converted.valid() ? std::optional{converted} : std::nullopt;
}

} // namespace rgn::ffi_detail
