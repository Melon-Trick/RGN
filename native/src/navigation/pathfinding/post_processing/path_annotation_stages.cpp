#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/path_annotation_stages.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/path_segment_evaluator.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace beyond_the_stars::post_processing_detail {
namespace {

constexpr float comparisonEpsilon = 1.0e-5F;

} // namespace

void PathAnnotationStages::buildCorridor(Path& path,
                                         const Volume& volume,
                                         const QueryOptions& options) {
    path.corridor.clear();
    if (path.points.empty())
        return;

    const float horizon = PathSegmentEvaluator::clearanceHorizon(volume, options);
    const float requestedSpacing = options.postProcessing.corridorSampleSpacing > 0.0F
                                       ? options.postProcessing.corridorSampleSpacing
                                       : volume.voxelSize() * 0.5F;
    const float spacing = std::min(requestedSpacing, volume.voxelSize() * 0.5F);
    path.minimumClearance = horizon;

    const auto appendSample = [&](Vec3 point) {
        const auto voxel = volume.worldToVoxel(point);
        if (!voxel)
            return;
        const float clearance = volume.clearanceAt(point, horizon);
        path.minimumClearance = std::min(path.minimumClearance, clearance);
        if (!path.corridor.empty() && path.corridor.back().voxel == *voxel)
            return;
        path.corridor.push_back({point,
                                 *voxel,
                                 std::max(0.0F, clearance - options.traversal.agentRadius),
                                 volume.id()});
    };

    appendSample(path.points.front().position);
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        const Vec3 start = path.points[index - 1].position;
        const Vec3 end = path.points[index].position;
        const float length = distance(start, end);
        const auto samples =
            std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(length / spacing)));
        for (std::size_t sample = 1; sample <= samples; ++sample) {
            appendSample(
                lerp(start, end, static_cast<float>(sample) / static_cast<float>(samples)));
        }
    }
}

void PathAnnotationStages::annotateTrajectory(Path& path,
                                              const Volume& volume,
                                              const QueryOptions& options) {
    const float horizon = PathSegmentEvaluator::clearanceHorizon(volume, options);
    for (std::size_t index = 0; index < path.points.size(); ++index) {
        PathPoint& point = path.points[index];
        if (const auto coordinate = volume.worldToVoxel(point.position))
            point.voxel = *coordinate;
        const Vec3 previous = index == 0 ? point.position : path.points[index - 1].position;
        const Vec3 next =
            index + 1 == path.points.size() ? point.position : path.points[index + 1].position;
        const Vec3 incoming = (point.position - previous).normalized();
        const Vec3 outgoing = (next - point.position).normalized();
        point.direction = index + 1 < path.points.size() ? outgoing : incoming;
        point.clearance = volume.clearanceAt(point.position, horizon);
        point.curvature = 0.0F;
        if (index > 0 && index + 1 < path.points.size()) {
            const float averageLength =
                0.5F * (distance(previous, point.position) + distance(point.position, next));
            if (averageLength > comparisonEpsilon) {
                const float cosine = std::clamp(dot(incoming, outgoing), -1.0F, 1.0F);
                point.curvature = std::acos(cosine) / averageLength;
            }
        }

        float speed = options.trajectory.maximumSpeed;
        if (point.curvature > comparisonEpsilon) {
            speed = std::min(
                speed, std::sqrt(options.trajectory.maximumLateralAcceleration / point.curvature));
        }
        if (options.traversal.preferredClearance > options.traversal.agentRadius) {
            const float desiredRoom =
                options.traversal.preferredClearance - options.traversal.agentRadius;
            const float availableRoom =
                std::max(0.0F, point.clearance - options.traversal.agentRadius);
            speed *= std::clamp(availableRoom / desiredRoom, 0.1F, 1.0F);
        }
        point.recommendedSpeed = speed;
    }
}

} // namespace beyond_the_stars::post_processing_detail
