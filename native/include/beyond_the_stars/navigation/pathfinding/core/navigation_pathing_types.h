#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_topology.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace beyond_the_stars {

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

struct NavigationPathCorridorSample {
    Vec3 center{};
    Int3 voxel{};
    float availableRadius{};
    VolumeId volume{};
    NavigationReferenceFrameId referenceFrame{};
};

struct PathVolumeRevision {
    VolumeId volume{};
    std::uint64_t revision{};

    constexpr bool operator==(const PathVolumeRevision&) const noexcept = default;
};

struct PathReferenceFrameRevision {
    NavigationReferenceFrameId frame{};
    std::uint64_t revision{};
    NavigationTransform transform{};

    constexpr bool operator==(const PathReferenceFrameRevision&) const noexcept = default;
};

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

struct PathPortalTraversal {
    NavigationPortal portal{};
    std::size_t pathPointIndex{};
};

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
    [[nodiscard]] bool empty() const noexcept {
        return points.empty();
    }
};

struct PathResult {
    PathStatus status{PathStatus::invalidRequest};
    Path path;
    std::string message;
    [[nodiscard]] explicit operator bool() const noexcept {
        return status == PathStatus::success || status == PathStatus::partial;
    }
};

} // namespace beyond_the_stars
