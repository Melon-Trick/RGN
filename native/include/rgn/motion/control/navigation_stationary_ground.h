#pragma once
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>
#include <span>

namespace rgn {
/// Visibility representation, separate from the selected shortest-path algorithm.
enum class StationaryVisibilityPolicy : std::uint32_t {
    materialized,
    deferred
};
[[nodiscard]] bool validStationaryVisibilityPolicy(StationaryVisibilityPolicy) noexcept;
/// Deferred supports CPU reverse LPA and D* Lite; materialized preserves all
/// existing supported combinations. Reject before geometry/staging, no fallback.
void requireStationaryGroundCompute(StationaryVisibilityPolicy,
                                    const NavigationIncrementalSettings&);
/// Conservative sphere around a body's physical center, in anchor coordinates.
/// Radius must bound every orientation. Motion is explicit: this proposal refuses
/// nonzero velocity/acceleration instead of treating an unknown moving body as parked.
struct NavigationStationaryGroundBody {
    Vec3 position, velocity, acceleration, centerOffset;
    float radius{};
};
/// Cumulative caller-owned work; refusals do not refund consumed geometry work.
struct NavigationStationaryGroundWork {
    std::size_t broadVisits{}, pairChecks{}, terrainChecks{};
};
struct NavigationStationaryGroundQuery {
    NavigationStationaryGroundBody mover;
    Vec3 target;
    std::span<const NavigationStationaryGroundBody> obstacles;
    const TrajectoryConstraint& terrain;
    float clearanceRadius, seedDeviation;
    /// Includes the mover plus every borrowed obstacle.
    std::size_t maximumBodies;
    /// Cumulative narrow sphere-oracle ceiling; broad visits are counted separately.
    /// This proposal quota is distinct from the later physical-intent step operation.
    std::size_t maximumPairChecks;
    /// Provider-only fine capture is unsupported here: useFineGraph must be false.
    NavigationIncrementalSettings routing;
    const QueryControl& execution;
    StationaryVisibilityPolicy visibilityPolicy{static_cast<StationaryVisibilityPolicy>(
        configuration::defaults::pathfinding::stationaryGround::visibilityPolicy)};
};
struct NavigationStationaryGroundResult {
    PathStatus status{PathStatus::invalidRequest};
    std::size_t written{}, expandedNodes{};
};
/// Upper bound on the output point count for B observations and a node quota.
/// Pure metadata: no allocation, callbacks or validation of a query. Saturates at
/// maximumNodes without overflow. A smaller output remains legal and can refuse
/// atomically. Bound follows the registered native seed families, including the
/// two endpoints; it is not an assertion that any route exists.
[[nodiscard]] std::size_t
navigationStationaryGroundRouteCapacity(std::size_t bodies, std::size_t maximumNodes) noexcept;
/// Synchronous proposal port, not authority to move, fit a curve or declare arrival.
/// Corner seeds use the mover's observed XY plane; both endpoints retain their
/// exact 3D coordinates. Only the full swept terrain oracle decides whether height
/// transitions are supported, including float-integrator drift. Obstacles and
/// controls are immutable borrowed snapshots throughout this call; caller includes
/// every fixed occupation, excludes the mover, and owns all read-set/revision guards.
/// Routing settings own their snapshot/ledger handle by value before any oracle call.
/// An external body is never made controllable. Observer must be absent (voxel telemetry
/// has no meaning here). Routing's nonnull shared ledger admits all dynamic geometry,
/// graph and search buffers; a distinct execution ledger is refused. Small facade /
/// empty graph owners, allocator overhead and caller-provided input/output are excluded;
/// this is no process-RSS bound. No buffer or callback is retained after return.
///
/// Output must not alias inputs or work. Output is untouched on refusal. On success it contains
/// only the written prefix; each proposed chord passed conservative sphere separation with the
/// native two numeric reserves and the unchanged terrain clearance. Stamp/control checks precede
/// publication; no host callback follows them. Unsupported mode/backend pairs throw
/// NavigationComputeNotSupported before geometry. Device capability is required only
/// when creating a router; a direct chord uses no router. No CPU fallback is supplied.
/// Other oracle exceptions propagate.
///
/// First try four circumscribed corners per obstacle. Only on noPath, rebuild
/// with up to three neck/exit seeds per unordered obstacle pair. In either graph,
/// an isolated endpoint enables at most eight tangent contact/exit proposals per
/// obstacle, under the same certifier and ledger. Existing arcs are retained and
/// only pairs involving new vertices are checked. Connected endpoints leave the
/// historical graph unchanged. All seeds use the mover's observed XY plane.
/// Both finite
/// visibility graphs remain incomplete: noPath never proves geometric impossibility.
/// Pair work and search expansions are cumulative across phases; node/arc/memory
/// quotas cap simultaneous storage. The first graph retires before the neck-phase
/// rebuild; endpoint augmentation retains its graph's already certified arcs.
/// For B obstacles, V1<=12B+2, V2<=12B+3B(B-1)/2+2 and Ei admitted arcs:
/// dense preparation O((V1^2+V2^2)*B) broad visits plus terrain callbacks,
/// O(max(V1+E1,V2+E2)) admitted buffers; existing router owns search.
/// A clear direct chord needs O(B) visits and O(1) local storage. Allocators, callbacks,
/// adjacency/sort, solving and destruction have their own costs and latency limits.
/// The materialized policy above remains the schema default. Explicit deferred
/// visibility evaluates only candidate chords after O(V^2) cheap distance work,
/// using O(V^2) bytes for unordered visibility and O(V) search/ID buffers. For U
/// evaluated pairs, geometry costs O(U*B) broad visits plus terrain callbacks;
/// row scans still cost O(V) and repeated repairs may spend more expansions.
/// Unknown hypotheses consume admitted visibility bytes, not stored portals;
/// maximumPortals admits two directed identities per certified unordered pair.
/// Every returned edge must be certified. All repairs/phases share the configured
/// expansion ceiling; no reset or fallback follows a quota refusal. Deferred
/// currently excludes batch/device combinations, even for a direct chord.
[[nodiscard]] NavigationStationaryGroundResult
proposeNavigationStationaryGroundRoute(const NavigationStationaryGroundQuery&,
                                       std::span<Vec3> output,
                                       NavigationStationaryGroundWork&);
} // namespace rgn
