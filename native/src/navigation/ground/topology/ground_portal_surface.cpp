#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_corridor_capture.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_surface.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

#include <array>
#include <cstddef>
#include <ground_query_mesh.h>
#include <memory>
#include <stdexcept>
#include <vector>

namespace beyond_the_stars::ground::portal_detail {

std::shared_ptr<const NavigationCorridorSnapshot>
SurfaceAccess::capture(const GroundNavigationProvider& provider) {
    if (!provider.valid())
        return {};
    const auto& state = *provider.implementation_;
    const auto& mesh = *state.mesh;
    std::vector<btsGroundQueryPolyRef> references;
    references.reserve(state.field.polygonCount);
    for (int index = 0; index < mesh.getMaxTiles(); ++index) {
        const auto* tile = mesh.getTile(index);
        if (!tile || !tile->header)
            continue;
        const auto base = mesh.getPolyRefBase(tile);
        for (int polygon = 0; polygon < tile->header->polyCount; ++polygon) {
            if (tile->polys[polygon].getType() == BTS_GROUND_QUERY_POLYTYPE_GROUND)
                references.push_back(base | static_cast<btsGroundQueryPolyRef>(polygon));
        }
    }
    auto surface =
        detail::captureCorridor(mesh, state.source, state.settings.cellHeight, references);
    if (!surface)
        throw std::runtime_error("Ground portal surface capture failed");
    return surface;
}

std::vector<std::array<Vec3, 2>>
SurfaceAccess::traversals(const GroundNavigationProvider& provider) {
    std::vector<std::array<Vec3, 2>> result;
    if (!provider.valid())
        return result;
    const auto& mesh = *provider.implementation_->mesh;
    for (int index = 0; index < mesh.getMaxTiles(); ++index) {
        const auto* tile = mesh.getTile(index);
        if (!tile || !tile->header)
            continue;
        for (int linkIndex = 0; linkIndex < tile->header->offMeshConCount; ++linkIndex) {
            const auto& polygon = tile->polys[tile->offMeshCons[linkIndex].poly];
            bool attached[2]{};
            for (auto edge = polygon.firstLink;
                 edge != BTS_GROUND_QUERY_NULL_LINK
                 && edge < static_cast<unsigned int>(tile->header->maxLinkCount);
                 edge = tile->links[edge].next) {
                const auto& link = tile->links[edge];
                if (link.ref != 0 && link.edge < 2)
                    attached[link.edge] = true;
            }
            if (!attached[0] || !attached[1])
                continue;
            std::array<Vec3, 2> endpoints;
            for (std::size_t end = 0; end < endpoints.size(); ++end) {
                const auto* vertex = tile->verts + static_cast<std::size_t>(polygon.verts[end]) * 3;
                endpoints[end] = {vertex[0], vertex[2], vertex[1]};
            }
            result.push_back(endpoints);
        }
    }
    return result;
}

} // namespace beyond_the_stars::ground::portal_detail
