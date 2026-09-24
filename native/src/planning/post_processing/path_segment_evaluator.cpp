#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/core/query_policy_invocation.h>
#include <beyond_the_stars/planning/core/traversal_cost_policy.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/planning/post_processing/path_segment_evaluator.h>
#include <beyond_the_stars/planning/search/navigation_query_filter.h> // IWYU pragma: keep
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace beyond_the_stars::post_processing_detail {
namespace {

constexpr float comparisonEpsilon = 1.0e-5F;

} // namespace

float PathSegmentEvaluator::clearanceHorizon(const Volume& volume,
                                             const QueryOptions& options) noexcept {
    return std::max({options.traversal.preferredClearance,
                     // Support uses a strict comparison with radius. Clamping the probe at
                     // that radius makes even empty space indistinguishable from contact.
                     options.traversal.agentRadius + volume.voxelSize(),
                     volume.voxelSize() * 4.0F});
}

NavigationPathSegmentEvaluation PathSegmentEvaluator::evaluate(const Volume& volume,
                                                               Vec3 start,
                                                               Vec3 end,
                                                               const QueryOptions& options) {
    NavigationPathSegmentEvaluation result;
    result.minimumClearance = clearanceHorizon(volume, options);
    if (!start.finite() || !end.finite())
        return result;
    if (options.policies.generic) {
        query_detail::QueryPolicyInvocation policy(options.policies.generic.get());
        if (!policy.allows(
                {navigation_domains::volume, volume.id(), volume.revision(), 0, 0, start, end}))
            return result;
    }
    const auto startVoxel = volume.worldToVoxel(start);
    const auto endVoxel = volume.worldToVoxel(end);
    if (!startVoxel || !endVoxel)
        return result;

    const float segmentLength = distance(start, end);
    if (segmentLength <= comparisonEpsilon) {
        result.validationSamples = 1;
        result.minimumClearance = volume.clearanceAt(start, result.minimumClearance);
        if (result.minimumClearance <= options.traversal.agentRadius)
            return result;
        result.valid = true;
        return result;
    }

    RaycastHit hit =
        NavigationRaycaster::trace(volume, start, end, options.traversal.agentRadius, true);
    bool continuousCertificate = false;
    if (hit.blocked) {
        // A colliding point on the chord is already a sufficient rejection witness.
        // Avoid the full swept proof for the many blocked neighbours of a search.
        if (volume.clearanceAt(hit.position, options.traversal.agentRadius + volume.voxelSize())
            <= options.traversal.agentRadius)
            return result;
        // The voxel-center radius test can reject an off-center chord whose swept body
        // is clear. Retain DDA for policy traversal, with continuous body certification.
        if (!VolumeTrajectoryConstraint(volume).permitsSegment(
                start, end, options.traversal.agentRadius))
            return result;
        continuousCertificate = true;
        hit = NavigationRaycaster::trace(volume, start, end, 0, true);
    }
    if (hit.blocked || hit.traversal.empty())
        return result;

    const float spacing = volume.voxelSize() * 0.5F;
    const auto sampleCount =
        std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(segmentLength / spacing)));
    const float coverageMargin = 0.5F * segmentLength / static_cast<float>(sampleCount);
    const float horizon = clearanceHorizon(volume, options);
    for (std::size_t sample = 0; sample <= sampleCount; ++sample) {
        const float alpha = static_cast<float>(sample) / static_cast<float>(sampleCount);
        const Vec3 position = lerp(start, end, alpha);
        const auto coordinate = volume.worldToVoxel(position);
        ++result.validationSamples;
        if (!coordinate)
            return result;
        const float centerOffset = distance(position, volume.voxelCenter(*coordinate));
        const float centerBound = std::max(
            0.0F,
            volume.clearance(*coordinate, horizon + centerOffset + coverageMargin) - centerOffset);
        float conservativeClearance = centerBound - coverageMargin;
        if (centerBound <= options.traversal.agentRadius + coverageMargin) {
            const float pointClearance = volume.clearanceAt(position, horizon + coverageMargin);
            // Exact contact is a collision witness, unlike the conservative coverage margin.
            if (pointClearance <= options.traversal.agentRadius)
                return result;
            conservativeClearance = std::max(0.0F, pointClearance - coverageMargin);
        }
        if (conservativeClearance <= options.traversal.agentRadius) {
            // Sampling can under-estimate clearance near a valid endpoint. Use the same
            // bounded swept-sphere proof as execution; never waive the body radius.
            if (!continuousCertificate
                && !VolumeTrajectoryConstraint(volume).permitsSegment(
                    start, end, options.traversal.agentRadius))
                return result;
            continuousCertificate = true;
        }
        result.minimumClearance =
            std::min(result.minimumClearance,
                     std::max(options.traversal.agentRadius, conservativeClearance));
    }

    const bool geometricCost =
        !options.policies.queryFilter && !options.policies.traversalCostCalculator
        && !options.policies.generic && options.traversal.fixedTraversalCost == 0.0F
        && options.traversal.clearanceWeight == 0.0F && options.traversal.slopeWeight == 0.0F;
    // DDA visits cells for collision coverage; its center-to-center staircase is not the
    // distance traveled along an any-angle edge. Keep explicit voxel cost policies intact.
    if (geometricCost || hit.traversal.size() == 1) {
        result.cost = segmentLength;
    } else {
        for (std::size_t index = 1; index < hit.traversal.size(); ++index) {
            const Int3 from = hit.traversal[index - 1];
            const Int3 to = hit.traversal[index];
            if (options.policies.queryFilter
                && !options.policies.queryFilter->allow(volume, from, to))
                return result;
            const float cost =
                pathfinding_detail::calculateEndpointTraversalCost(volume, options, from, to);
            if (!std::isfinite(cost))
                return result;
            result.cost += cost;
        }
    }
    result.valid = true;
    return result;
}

bool PathSegmentEvaluator::validate(const Path& path,
                                    const Volume& volume,
                                    const QueryOptions& options,
                                    std::size_t* validationSamples) {
    if (path.points.empty())
        return false;

    NavigationPathSegmentEvaluation result;
    result.valid = true;
    result.minimumClearance = clearanceHorizon(volume, options);
    for (std::size_t index = 1; result.valid && index < path.points.size(); ++index) {
        const auto segment =
            evaluate(volume, path.points[index - 1].position, path.points[index].position, options);
        result.validationSamples += segment.validationSamples;
        result.valid = segment.valid;
        result.cost += segment.cost;
        result.minimumClearance = std::min(result.minimumClearance, segment.minimumClearance);
    }
    if (validationSamples)
        *validationSamples += result.validationSamples;
    return result.valid;
}

} // namespace beyond_the_stars::post_processing_detail
