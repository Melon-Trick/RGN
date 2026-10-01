#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_cost.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_strategy.h>
#include <beyond_the_stars/planning/post_processing/path_segment_evaluator.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace beyond_the_stars::post_processing_detail {
namespace {

// Uniform polynomial retained for legacy query subdivisions. The trajectory
// fitter uses centripetal knots; substituting it would change this contract.
Vec3 catmullRom(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, float t) noexcept {
    const float t2 = t * t;
    const float t3 = t2 * t;
    return (p1 * 2.0F + (p2 - p0) * t + (p0 * 2.0F - p1 * 5.0F + p2 * 4.0F - p3) * t2
            + (-p0 + p1 * 3.0F - p2 * 3.0F + p3) * t3)
           * 0.5F;
}

} // namespace

void smoothUniformCatmullRom(Path& path, const Volume& volume, const QueryOptions& options) {
    if (options.postProcessing.smoothingSubdivisions == 0 || path.points.size() < 3)
        return;
    const auto subdivisions =
        std::min<std::uint32_t>(options.postProcessing.smoothingSubdivisions, 64);
    const std::vector<PathPoint> source = path.points;
    std::vector<PathPoint> smoothed;
    smoothed.reserve((source.size() - 1) * subdivisions + 1);
    smoothed.push_back(source.front());

    for (std::size_t index = 0; index + 1 < source.size(); ++index) {
        ++path.postProcess.smoothingAttempts;
        const Vec3 p0 = index == 0 ? source[index].position : source[index - 1].position;
        const Vec3 p1 = source[index].position;
        const Vec3 p2 = source[index + 1].position;
        const Vec3 p3 = index + 2 < source.size() ? source[index + 2].position : p2;
        const auto original = PathSegmentEvaluator::evaluate(volume, p1, p2, options);
        path.postProcess.validationSamples += original.validationSamples;

        std::vector<PathPoint> candidate;
        candidate.reserve(subdivisions);
        Vec3 previous = p1;
        float candidateCost{};
        bool valid = original.valid;
        for (std::uint32_t step = 1; valid && step <= subdivisions; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(subdivisions);
            const Vec3 point = catmullRom(p0, p1, p2, p3, t);
            const auto voxel = volume.worldToVoxel(point);
            if (!voxel) {
                valid = false;
                break;
            }
            const auto evaluation =
                PathSegmentEvaluator::evaluate(volume, previous, point, options);
            path.postProcess.validationSamples += evaluation.validationSamples;
            if (!evaluation.valid) {
                valid = false;
                break;
            }
            candidateCost += evaluation.cost;
            candidate.push_back({point, source[index + 1].volume, *voxel});
            previous = point;
        }
        if (valid && acceptsOptimizationCost(candidateCost, original.cost, options)) {
            smoothed.insert(smoothed.end(), candidate.begin(), candidate.end());
            ++path.postProcess.acceptedSmoothSegments;
        } else {
            smoothed.push_back(source[index + 1]);
        }
    }
    path.points = std::move(smoothed);
}

} // namespace beyond_the_stars::post_processing_detail
