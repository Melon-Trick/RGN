#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include <bts_editor/region_mesh.h>

namespace bts_editor {
std::vector<RegionTriangle>
captureRegions(const beyond_the_stars::GroundNavigationProvider& provider) {
    std::vector<RegionTriangle> result;
    const auto surface = provider.debugSurface();
    if (!surface)
        return result;
    std::unordered_map<std::uint64_t, std::uint32_t> regions;
    for (const auto& polygon : provider.debugSnapshot().polygons)
        regions.emplace(polygon.reference, polygon.region);
    result.reserve(surface->triangles.size());
    for (const auto& cell : surface->cells) {
        const auto region = regions.at(cell.reference);
        for (std::size_t i = 0; i < cell.triangleCount; ++i) {
            const auto& triangle = surface->triangles[cell.firstTriangle + i];
            result.push_back({{surface->vertices[triangle[0]],
                               surface->vertices[triangle[1]],
                               surface->vertices[triangle[2]]},
                              region});
        }
    }
    return result;
}
} // namespace bts_editor
