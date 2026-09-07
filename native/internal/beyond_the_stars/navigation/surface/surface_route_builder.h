#pragma once

#include <beyond_the_stars/navigation/surface/surface_graph.h>

#include <span>

namespace beyond_the_stars::foundation_detail {
class BudgetMemoryResource;
}

namespace beyond_the_stars::surface_detail {

/// Unfolds a selected triangle strip, pulls its funnel and lifts portal crossings back to 3D.
/// Every emitted segment belongs to its selected triangle; no chord may skip a surface fold.
/// Owns only O(selected patches) geometry, not the provider's complete mutable graph.
/// Reconstruction is independent of generic shortcutting: a 3D shortcut would erase folded support.
/// Funnel restarts are work-budgeted; deadline/cancellation cover every linear output pass.
/// Point-agent geometry only: this is support evidence, not a swept-body/continuous certificate.
/// The borrowed memory resource admits temporary portals/corners and must outlive this call.
/// Returned Path and corridor buffers use independent ownership, never this stack-owned resource.
[[nodiscard]] PathResult buildSurfaceRoute(const SurfaceGraph& graph,
                                           std::span<const std::size_t> chain,
                                           Vec3 start,
                                           Vec3 goal,
                                           const QueryOptions& options,
                                           foundation_detail::BudgetMemoryResource* memory);

} // namespace beyond_the_stars::surface_detail
