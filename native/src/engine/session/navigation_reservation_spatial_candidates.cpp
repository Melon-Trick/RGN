#include <rgn/engine/session/reservation_route_candidates.h>
#include <rgn/engine/session/reservation_route_occupancy.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/query_waypoint_proposals.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <utility>

#include "rgn/engine/routing/navigation_reservation_route_catalog.h"
#include "rgn/engine/session/reservation_spatial_candidate.h"
#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/navigation/foundation/navigation_types.h"
#include "rgn/planning/core/navigation_corridor.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_options.h"
#include "rgn/world/geometry/trajectory_constraint.h"

namespace rgn::engine_detail {
std::optional<query_detail::QueryWaypointProposal>
ReservationSpatialExclusion::proposal(const QueryPolicyContext& context,
                                      std::size_t index) const noexcept {
    if (index >= size() || context.domain != stamp_.domain || context.source != stamp_.source
        || context.revision != stamp_.revision || context.referenceFrame || context.frameRevision
        || referenceFrame_ || frameRevision_ || !patch_.valid())
        return std::nullopt;
    // Closed exclusion: choose the immediate representable exterior, not a
    // handwritten distance/margin. Four corners/eight oriented sides are
    // O(1) time/stack with no allocation or retained growth. Native queries,
    // projection, filtering, fitting and publication have separate costs.
    const auto low = -std::numeric_limits<float>::infinity();
    const auto high = std::numeric_limits<float>::infinity();
    const float left = std::nextafter(patch_.min.x, low);
    const float right = std::nextafter(patch_.max.x, high);
    const float bottom = std::nextafter(patch_.min.y, low);
    const float top = std::nextafter(patch_.max.y, high);
    const float z = patch_.center().z;
    const std::array<Vec3, cornerCount> corners{
        {{left, bottom, z}, {right, bottom, z}, {right, top, z}, {left, top, z}}};
    const auto first = index / directionCount;
    const auto next = (first + (index % directionCount ? cornerCount - 1 : 1)) % corners.size();
    if (!corners[first].finite() || !corners[next].finite())
        return std::nullopt;
    return query_detail::QueryWaypointProposal{{corners[first], corners[next]}};
}

std::optional<QueryOptions>
spatialReservationRouteCandidate(const MotionPlan& plan,
                                 const QueryOptions& original,
                                 std::size_t candidate,
                                 const NavigationReservationRouteCatalogSettings& settings) {
    if (candidate == 0 || candidate >= settings.maximumRoutes || plan.segmentCount() == 0)
        return std::nullopt;
    // Select the longest provider-local continuous leaf. Actions and changing reference frames
    // remain explicit; we never fabricate a detour by interpolating through a transition.
    std::optional<MotionPlan> selected;
    double selectedLength{};
    for (std::size_t i = 0; i < plan.segmentCount(); ++i) {
        const auto leaf = plan.segment(i);
        if (!leaf || !leaf->constraintStamp() || leaf->path().points.size() < 2)
            continue;
        double length{};
        const auto& path = leaf->path();
        for (std::size_t j = 1; j < path.points.size(); ++j)
            length += static_cast<double>(
                (path.points[j].position - path.points[j - 1].position).length());
        if (std::isfinite(length) && length > selectedLength) {
            selectedLength = length;
            selected = leaf;
        }
    }
    if (!selected)
        return std::nullopt;
    const auto& path = selected->path();
    const auto frame = path.points.front().referenceFrame;
    if (std::ranges::any_of(path.points,
                            [frame](const auto& point) { return point.referenceFrame != frame; }))
        return std::nullopt;
    std::uint64_t frameRevision{};
    if (frame) {
        const auto revision = std::ranges::find(
            path.referenceFrameRevisions, frame, &PathReferenceFrameRevision::frame);
        if (revision == path.referenceFrameRevisions.end())
            return std::nullopt;
        frameRevision = revision->revision;
    }
    double remaining = selectedLength * static_cast<double>(candidate)
                       / static_cast<double>(settings.maximumRoutes);
    Vec3 center = path.points.back().position;
    std::size_t segment = path.points.size() - 1;
    for (std::size_t i = 1; i < path.points.size(); ++i) {
        const auto delta = path.points[i].position - path.points[i - 1].position;
        const double length = static_cast<double>(delta.length());
        if (length > 0 && remaining <= length) {
            center = path.points[i - 1].position + delta * static_cast<float>(remaining / length);
            segment = i;
            break;
        }
        remaining -= length;
    }
    const float radius = std::min({settings.exclusionRadius,
                                   (center - plan.path().points.front().position).length() * .25F,
                                   (center - plan.path().points.back().position).length() * .25F});
    if (!(radius > 0) || !std::isfinite(radius))
        return std::nullopt;
    const Vec3 extent{radius, radius, radius};
    const Aabb patch{center - extent, center + extent};
    if (!patch.valid())
        return std::nullopt;
    // Physical wrappers may add body/capability provenance to their constraint stamp.
    // Query callbacks identify the provider generation retained by the route corridor.
    auto source = selected->constraintStamp();
    std::uint64_t cellReference{};
    auto nearest =
        std::pair{std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity()};
    if (!path.topology.empty()) {
        source.reset();
        for (const auto& span : path.topology) {
            if (span.firstPathPoint >= segment || span.lastPathPoint < segment)
                continue;
            const auto& snapshot = span.geometry.snapshot;
            if (!snapshot || !span.geometry.valid() || snapshot->referenceFrame != frame
                || snapshot->frameRevision != frameRevision)
                return std::nullopt;
            const TrajectoryConstraintStamp candidateSource{
                snapshot->domain, snapshot->source, snapshot->revision};
            if (source && *source != candidateSource)
                return std::nullopt;
            source = candidateSource;
            // A geometric patch alone can miss the portal midpoint used by a fine search,
            // then reject its reconstructed path. Exclude one interior captured cell too,
            // using only the common corridor/reference contract, never backend internals.
            const auto cells = span.geometry.cells();
            for (std::size_t i = 1; i + 1 < cells.size(); ++i) {
                const auto& cell = cells[i];
                if (!cell.reference || cell.transition || cell.vertexCount == 0
                    || cell.reference == cells.front().reference
                    || cell.reference == cells.back().reference)
                    continue;
                const auto vertices =
                    std::span(snapshot->vertices).subspan(cell.firstVertex, cell.vertexCount);
                Aabb bounds{vertices.front(), vertices.front()};
                for (const auto vertex : vertices) {
                    bounds.min.x = std::min(bounds.min.x, vertex.x);
                    bounds.min.y = std::min(bounds.min.y, vertex.y);
                    bounds.min.z = std::min(bounds.min.z, vertex.z);
                    bounds.max.x = std::max(bounds.max.x, vertex.x);
                    bounds.max.y = std::max(bounds.max.y, vertex.y);
                    bounds.max.z = std::max(bounds.max.z, vertex.z);
                }
                if (bounds.contains(path.points.front().position)
                    || bounds.contains(path.points.back().position))
                    continue;
                const auto score = std::pair{distanceSquared(bounds.closestPoint(center), center),
                                             distanceSquared(bounds.center(), center)};
                if (score < nearest) {
                    nearest = score;
                    cellReference = cell.reference;
                }
            }
        }
        if (!source)
            return std::nullopt;
    }
    return reservationSpatialCandidate(
        original, *source, patch, frame, frameRevision, cellReference);
}
} // namespace rgn::engine_detail

namespace rgn::engine_detail {
ReservationRouteCandidateResult
spatialReservationRouteCandidate(const ReservationRouteCandidateContext& context) {
    if (!context.occupancy)
        context.occupancy = reservationOccupancyQuery(context.plan,
                                                      context.original,
                                                      context.occupants,
                                                      context.self,
                                                      context.margin,
                                                      context.budget,
                                                      context.shared);
    if (!context.occupancy)
        return {};
    auto query = spatialReservationRouteCandidate(
        context.plan, *context.occupancy, context.option, context.settings);
    return {query ? PathStatus::success : PathStatus::noPath, std::move(query), std::nullopt};
}
} // namespace rgn::engine_detail
