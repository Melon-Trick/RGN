#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/planning/core/navigation_corridor.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace beyond_the_stars {

/// Terminal outcome of a path query.
enum class PathStatus {
    success,
    partial,
    noPath,
    invalidRequest,
    budgetExceeded,
    staleVolume,
    cancelled,
    timedOut,
};

/// One engine-neutral waypoint with motion, clearance and frame metadata.
struct PathPoint {
    Vec3 position{};
    VolumeId volume{};
    Int3 voxel{};
    Vec3 direction{};
    Vec3 facingDirection{};
    float clearance{};
    float curvature{};
    float recommendedSpeed{};
    NavigationReferenceFrameId referenceFrame{};
};

/// Clearance sample describing the traversable corridor around a path.
struct NavigationPathCorridorSample {
    Vec3 center{};
    Int3 voxel{};
    float availableRadius{};
    VolumeId volume{};
    NavigationReferenceFrameId referenceFrame{};
};

/// Volume generation captured by a path for staleness checks.
struct PathVolumeRevision {
    VolumeId volume{};
    std::uint64_t revision{};

    constexpr bool operator==(const PathVolumeRevision&) const noexcept = default;
};

/// Moving-frame generation and transform captured by a path.
struct PathReferenceFrameRevision {
    NavigationReferenceFrameId frame{};
    std::uint64_t revision{};
    NavigationTransform transform{};

    constexpr bool operator==(const PathReferenceFrameRevision&) const noexcept = default;
};

/// Detailed simplification, smoothing and validation work counters.
struct NavigationPathPostProcessStats {
    std::size_t rawPointCount{};
    std::size_t finalPointCount{};
    std::size_t shortcutAttempts{};
    std::size_t acceptedShortcuts{};
    std::size_t smoothingAttempts{};
    std::size_t acceptedSmoothSegments{};
    std::size_t validationSamples{};
    bool revertedToRawPath{};
};

/// Portal crossed at a particular path point.
struct PathPortalTraversal {
    NavigationPortal portal{};
    std::size_t pathPointIndex{};
};

/// Explicit provider-local discontinuity, not a registered inter-provider transition ID.
/// The source build and cell reference identify the chosen immutable corridor link. Its two
/// adjacent points are the ordered physical endpoints; no walkable support is implied between
/// them. This is link provenance, not a simulation or an action-execution certificate.
struct NavigationPathDiscontinuity {
    std::uint64_t source{};
    std::uint64_t reference{};
    std::size_t entryPathPoint{};
    std::size_t exitPathPoint{};

    [[nodiscard]] bool valid(std::size_t pointCount) const noexcept {
        return source != 0 && reference != 0 && entryPathPoint < exitPathPoint
               && exitPathPoint < pointCount && exitPathPoint - entryPathPoint == 1;
    }
};

/// Complete discrete route and all metadata needed to validate or execute it.
struct Path {
    std::vector<PathPoint> points;
    std::vector<NavigationPathCorridorSample> corridor;
    std::vector<PathVolumeRevision> volumeRevisions;
    std::vector<PathReferenceFrameRevision> referenceFrameRevisions;
    std::vector<PathPortalTraversal> portalTraversals;
    NavigationPathPostProcessStats postProcess{};
    float cost{};
    std::size_t expandedNodes{};
    std::size_t lineOfSightChecks{};
    std::uint64_t volumeRevision{};
    LayerIndex hierarchyLayer{NodeAddress::invalidLayer};
    std::size_t hierarchyExpandedNodes{};
    bool hierarchyFallback{};
    float length{};
    float minimumClearance{};
    /// Immutable provider-local cells and surface detail, scoped to their route ranges.
    std::vector<NavigationCorridorSpan> topology;
    /// Ordered link occurrences retained across composition and execution-range extraction.
    std::vector<NavigationPathDiscontinuity> discontinuities;
    [[nodiscard]] bool empty() const noexcept {
        return points.empty();
    }
};

/// Path query outcome, route and actionable diagnostic message.
struct PathResult {
    PathStatus status{PathStatus::invalidRequest};
    Path path;
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

/// Lightweight result used while comparing provider-local candidates in a higher-level graph.
/// Providers may attach an already materialized path when estimating it is not cheaper than
/// building it; otherwise the selected candidate is materialized exactly once after graph search.
struct PathEstimate {
    PathStatus status{PathStatus::invalidRequest};
    float cost{std::numeric_limits<float>::infinity()};
    /// Actual endpoint reached. For partial results this is the reachable frontier, never the
    /// originally requested endpoint.
    Vec3 endpoint{};
    std::optional<Path> materializedPath;
    std::string message;
    /// Spatial uncertainty of endpoint projection for nearest-provider selection, in world units.
    /// Zero requests exact comparison. This is resolution metadata, not permission to bridge
    /// missing geometry, and must remain tied to the same provider snapshot as the estimate.
    float endpointProjectionTolerance{};
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

} // namespace beyond_the_stars
