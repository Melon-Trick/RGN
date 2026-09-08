#include <beyond_the_stars/navigation/ground/ground_corridor_capture.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_surface.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>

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

} // namespace beyond_the_stars::ground::portal_detail
