#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/topology/ground_tile_coordinate.h>
#include <beyond_the_stars/navigation/topology/navigation_transition_portal.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <memory>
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
    NavigationTransitionPortal portal;

    bool operator==(const PortalConnection&) const noexcept = default;
};

/// Generates reciprocal continuous apertures for every compatible polygon-pair seam interval.
/// Only positive-width intersections with the shared core boundary may create a portal: nearby
/// disconnected surfaces are never joined by nearest-point projection. Separate passages and
/// floors are retained without a per-seam sample cap. Height compatibility follows maximumClimb;
/// point projections must remain at the selected seam location.
///
/// Tile lookup is O(T log T), with only east/north neighbors visited. Per seam, sorted interval
/// pairing costs O(A*B) worst-case for A/B intersecting polygons and retains O(A+B+P) scratch for
/// P compatible intervals. The stream's tile/polygon budgets bound the input. Midpoints guide the
/// high-level search; continuous apertures then allow provider-validated route refinement. The
/// selected high-level route is unchanged, so monolithic shortest-path equivalence is not implied.
/// Regression: ground-streaming compares separated passages, stacked floors and gaps to the
/// monolithic oracle in both directions and at negative coordinates.
/// Does not mutate a planner or assign graph IDs. Output order is deterministic by lattice
/// coordinate and aperture; invalid settings return no connections. Scratch/output allocation
/// failure propagates before the caller begins publishing these connections.
[[nodiscard]] std::vector<PortalConnection> generatePortals(std::span<const PortalTile> tiles,
                                                            const GroundBuildSettings& settings);

} // namespace beyond_the_stars::ground::portal_detail
