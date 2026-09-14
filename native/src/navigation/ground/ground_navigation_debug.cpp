#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_state.h>
#include <beyond_the_stars/navigation/ground/topology/ground_portal_surface.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ground_query_mesh.h>
#include <memory>
#include <mutex>
#include <unordered_set>

namespace beyond_the_stars {

std::shared_ptr<const NavigationCorridorSnapshot> GroundNavigationProvider::debugSurface() const {
    return ground::portal_detail::SurfaceAccess::capture(*this);
}

GroundDebugSnapshot GroundNavigationProvider::debugSnapshot() const {
    GroundDebugSnapshot snapshot;
    if (!valid())
        return snapshot;

    Implementation::QueryTrace trace;
    {
        std::scoped_lock lock(implementation_->traceMutex);
        trace = implementation_->lastTrace;
    }
    snapshot.queryState = trace.state;
    snapshot.extractionFailure = trace.extractionFailure;
    snapshot.queryStart = trace.start;
    snapshot.queryGoal = trace.goal;
    snapshot.projectedStart = trace.projectedStart;
    snapshot.projectedGoal = trace.projectedGoal;
    snapshot.hasProjectedStart = trace.hasProjectedStart;
    snapshot.hasProjectedGoal = trace.hasProjectedGoal;
    snapshot.corridorPolygonCount = trace.corridor.size();

    const std::unordered_set<btsGroundQueryPolyRef> corridor(trace.corridor.begin(),
                                                             trace.corridor.end());
    const std::unordered_set<btsGroundQueryPolyRef> explored(trace.explored.begin(),
                                                             trace.explored.end());
    const btsGroundQueryPolyRef frontierReference =
        trace.corridor.empty() ? 0 : trace.corridor.back();
    const btsGroundQueryNavMesh* navigationMesh = implementation_->mesh;
    for (int tileIndex = 0; tileIndex < navigationMesh->getMaxTiles(); ++tileIndex) {
        const btsGroundQueryMeshTile* tile = navigationMesh->getTile(tileIndex);
        if (!tile || !tile->header)
            continue;
        GroundDebugTile debugTile;
        debugTile.bounds = {{tile->header->bmin[0], tile->header->bmin[2], tile->header->bmin[1]},
                            {tile->header->bmax[0], tile->header->bmax[2], tile->header->bmax[1]}};
        debugTile.gridX = tile->header->x;
        debugTile.gridY = tile->header->y;
        debugTile.layer = tile->header->layer;
        debugTile.firstPolygon = snapshot.polygons.size();

        const btsGroundQueryPolyRef base = navigationMesh->getPolyRefBase(tile);
        const int groundPolygonCount = std::min(tile->header->polyCount, tile->header->offMeshBase);
        for (int polygonIndex = 0; polygonIndex < groundPolygonCount; ++polygonIndex) {
            const btsGroundQueryPoly& polygon = tile->polys[polygonIndex];
            if (polygon.getType() != BTS_GROUND_QUERY_POLYTYPE_GROUND)
                continue;
            GroundDebugPolygon debugPolygon;
            if (static_cast<std::size_t>(polygonIndex) < implementation_->polygonRegions.size())
                debugPolygon.region =
                    implementation_->polygonRegions[static_cast<std::size_t>(polygonIndex)];
            debugPolygon.vertexCount = polygon.vertCount;
            debugPolygon.reference =
                static_cast<std::uint64_t>(base | static_cast<btsGroundQueryPolyRef>(polygonIndex));
            debugPolygon.area = polygon.getArea();
            const btsGroundQueryPolyRef reference =
                static_cast<btsGroundQueryPolyRef>(debugPolygon.reference);
            debugPolygon.explored = explored.contains(reference);
            debugPolygon.corridor = corridor.contains(reference);
            debugPolygon.start = reference == trace.startReference;
            debugPolygon.goal = reference == trace.goalReference;
            debugPolygon.frontier =
                reference == frontierReference && trace.state != GroundDebugQueryState::success;
            for (std::size_t vertexIndex = 0; vertexIndex < debugPolygon.vertexCount;
                 ++vertexIndex) {
                const std::size_t offset =
                    static_cast<std::size_t>(polygon.verts[vertexIndex]) * 3U;
                debugPolygon.vertices[vertexIndex] = {
                    tile->verts[offset], tile->verts[offset + 2U], tile->verts[offset + 1U]};
            }
            snapshot.polygons.push_back(debugPolygon);
        }
        debugTile.polygonCount = snapshot.polygons.size() - debugTile.firstPolygon;
        snapshot.tiles.push_back(debugTile);

        for (int linkIndex = 0; linkIndex < tile->header->offMeshConCount; ++linkIndex) {
            const btsGroundQueryOffMeshConnection& link = tile->offMeshCons[linkIndex];
            const btsGroundQueryPolyRef reference =
                base | static_cast<btsGroundQueryPolyRef>(link.poly);
            bool startAttached = false;
            bool endAttached = false;
            const btsGroundQueryPoly& linkPolygon = tile->polys[link.poly];
            for (unsigned int queryLinkIndex = linkPolygon.firstLink;
                 queryLinkIndex != BTS_GROUND_QUERY_NULL_LINK
                 && queryLinkIndex < static_cast<unsigned int>(tile->header->maxLinkCount);) {
                const btsGroundQueryLink& queryLink = tile->links[queryLinkIndex];
                if (queryLink.ref != 0) {
                    startAttached = startAttached || queryLink.edge == 0;
                    endAttached = endAttached || queryLink.edge == 1;
                }
                queryLinkIndex = queryLink.next;
            }
            snapshot.links.push_back({{link.pos[0], link.pos[2], link.pos[1]},
                                      {link.pos[3], link.pos[5], link.pos[4]},
                                      link.rad,
                                      link.userId,
                                      (link.flags & BTS_GROUND_QUERY_OFFMESH_CON_BIDIR) != 0,
                                      corridor.contains(reference),
                                      startAttached,
                                      endAttached});
        }
    }
    snapshot.links.insert(snapshot.links.end(),
                          implementation_->rejectedLinks.begin(),
                          implementation_->rejectedLinks.end());
    return snapshot;
}

} // namespace beyond_the_stars
