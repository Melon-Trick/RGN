#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/topology/ground_tile_coordinate.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/world/topology/navigation_transition_portal.h>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace beyond_the_stars::ground::portal_detail {

struct PortalTile {
    TileCoordinate coordinate;
    Aabb coreBounds{};
    NavProviderId providerId{};
    std::shared_ptr<const GroundNavigationProvider> provider;
};

/// Geometry-only connection; the Engine assigns transition IDs and publishes the graph separately.
struct PortalConnection {
    NavProviderId fromProvider{};
    NavProviderId toProvider{};
    Vec3 entry{};
    Vec3 exit{};
    /// Empty for a zero-distance handoff at an attached traversal endpoint in the tile overlap.
    std::optional<NavigationTransitionPortal> portal;

    bool operator==(const PortalConnection&) const noexcept = default;
};

/// Generates reciprocal continuous apertures and zero-distance action-endpoint handoffs.
/// Simplified polygon vertices are not a height oracle on nonplanar terrain. Capture uses the
/// same immutable detail triangulation as queries, independently of mutable renderer traces.
/// Exactly collinear touching intervals within one cell are merged, preserving its full aperture
/// on flat ground. Height kinks, separate cells and positive gaps are never merged.
/// Only positive-width intersections with the shared core boundary may create a portal: nearby
/// disconnected surfaces are never joined by nearest-point projection. Separate passages and
/// floors are retained without a per-seam sample cap. Height compatibility follows maximumClimb;
/// point projections must remain at the selected seam location.
/// Fully attached links crossing that boundary additionally contribute their snapped endpoints.
/// A point handoff is admitted only if both providers project it to the same XYZ within numerical
/// tolerance. It contributes no action: the local provider must still traverse the directed link.
/// No midpoint is invented over a void. Endpoints are sorted/deduplicated without a sample cap.
///
/// Surface capture is O(V+D+C) for vertices, detail triangles and cells, bounded by the baked mesh.
/// Link capture scans their adjacency lists once. L crossing links add O(L log L) sorting and
/// O(L) point projections/output per seam; the expanded graph can increase query cost.
/// Tile lookup is O(T log T), with only east/north neighbors visited. Per seam, interval extraction
/// and coalescing cost O(D log D); pairing costs O(A*B) worst-case for A/B surface intervals and
/// retains O(A+B+P) scratch for P compatible intervals. The stream's baked-mesh budgets bound
/// input. Midpoints guide the high-level search; continuous apertures then allow provider-validated
/// route refinement. The high-level selection policy is unchanged, so monolithic shortest-path
/// equivalence is not implied. Regression: ground-streaming compares separated passages, stacked
/// floors and gaps to the monolithic oracle in both directions and at negative coordinates.
/// ground-corpus.dungeon uses unmodified Recast geometry, both query directions, refinement and a
/// local geometry removal. Does not mutate a planner or assign graph IDs. Output order is
/// deterministic by lattice coordinate and aperture; invalid settings return no connections.
/// Scratch/output allocation failure propagates before the caller begins publishing these
/// connections.
[[nodiscard]] std::vector<PortalConnection> generatePortals(std::span<const PortalTile> tiles,
                                                            const GroundBuildSettings& settings);

} // namespace beyond_the_stars::ground::portal_detail
