#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/ground_navigation_state.h>
#include <rgn/navigation/ground/topology/ground_portal_surface.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ground_query_mesh.h>
#include <memory>
#include <mutex>
#include <unordered_set>

namespace rgn {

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

    const std::unordered_set<rgnGroundQueryPolyRef> corridor(trace.corridor.begin(),
                                                             trace.corridor.end());
    const std::unordered_set<rgnGroundQueryPolyRef> explored(trace.explored.begin(),
                                                             trace.explored.end());
    const rgnGroundQueryPolyRef frontierReference =
        trace.corridor.empty() ? 0 : trace.corridor.back();
    const rgnGroundQueryNavMesh* navigationMesh = implementation_->mesh;
    for (int tileIndex = 0; tileIndex < navigationMesh->getMaxTiles(); ++tileIndex) {
        const rgnGroundQueryMeshTile* tile = navigationMesh->getTile(tileIndex);
        if (!tile || !tile->header)
            continue;
        GroundDebugTile debugTile;
        debugTile.bounds = {{tile->header->bmin[0], tile->header->bmin[2], tile->header->bmin[1]},
                            {tile->header->bmax[0], tile->header->bmax[2], tile->header->bmax[1]}};
        debugTile.gridX = tile->header->x;
        debugTile.gridY = tile->header->y;
        debugTile.layer = tile->header->layer;
        debugTile.firstPolygon = snapshot.polygons.size();

        const rgnGroundQueryPolyRef base = navigationMesh->getPolyRefBase(tile);
        const int groundPolygonCount = std::min(tile->header->polyCount, tile->header->offMeshBase);
        for (int polygonIndex = 0; polygonIndex < groundPolygonCount; ++polygonIndex) {
            const rgnGroundQueryPoly& polygon = tile->polys[polygonIndex];
            if (polygon.getType() != RGN_GROUND_QUERY_POLYTYPE_GROUND)
                continue;
            GroundDebugPolygon debugPolygon;
            if (static_cast<std::size_t>(polygonIndex) < implementation_->polygonRegions.size())
                debugPolygon.region =
                    implementation_->polygonRegions[static_cast<std::size_t>(polygonIndex)];
            debugPolygon.vertexCount = polygon.vertCount;
            debugPolygon.reference =
                static_cast<std::uint64_t>(base | static_cast<rgnGroundQueryPolyRef>(polygonIndex));
            debugPolygon.area = polygon.getArea();
            const rgnGroundQueryPolyRef reference =
                static_cast<rgnGroundQueryPolyRef>(debugPolygon.reference);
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
            const rgnGroundQueryOffMeshConnection& link = tile->offMeshCons[linkIndex];
            const rgnGroundQueryPolyRef reference =
                base | static_cast<rgnGroundQueryPolyRef>(link.poly);
            bool startAttached = false;
            bool endAttached = false;
            const rgnGroundQueryPoly& linkPolygon = tile->polys[link.poly];
            for (unsigned int queryLinkIndex = linkPolygon.firstLink;
                 queryLinkIndex != RGN_GROUND_QUERY_NULL_LINK
                 && queryLinkIndex < static_cast<unsigned int>(tile->header->maxLinkCount);) {
                const rgnGroundQueryLink& queryLink = tile->links[queryLinkIndex];
                if (queryLink.ref != 0) {
                    startAttached = startAttached || queryLink.edge == 0;
                    endAttached = endAttached || queryLink.edge == 1;
                }
                queryLinkIndex = queryLink.next;
            }
            // Attached polygon vertices own the published action endpoints; pos retains the
            // generation targets used by attachment. Keep unattached diagnostics at their target.
            const float* start =
                startAttached ? tile->verts + static_cast<std::size_t>(linkPolygon.verts[0]) * 3
                              : link.pos;
            const float* end =
                endAttached ? tile->verts + static_cast<std::size_t>(linkPolygon.verts[1]) * 3
                            : link.pos + 3;
            snapshot.links.push_back({{start[0], start[2], start[1]},
                                      {end[0], end[2], end[1]},
                                      link.rad,
                                      link.userId,
                                      (link.flags & RGN_GROUND_QUERY_OFFMESH_CON_BIDIR) != 0,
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

} // namespace rgn
