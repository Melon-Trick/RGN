#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_stream_partition.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>

#include <memory>
#include <span>
#include <vector>

namespace beyond_the_stars::ground::streaming_detail {

struct PortalTile {
    TileCoordinate coordinate;
    Aabb coreBounds{};
    NavProviderId providerId{};
    std::shared_ptr<const GroundNavigationProvider> provider;
};

/// Rebuilds reciprocal continuous apertures for every compatible polygon-pair seam interval.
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
[[nodiscard]] std::vector<NavTransitionId>
rebuildPortalTopology(MultiDomainPlanner& planner,
                      std::span<const PortalTile> tiles,
                      std::span<const NavTransitionId> previousTransitions,
                      const GroundBuildSettings& settings);

} // namespace beyond_the_stars::ground::streaming_detail
