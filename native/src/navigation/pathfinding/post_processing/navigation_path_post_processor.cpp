#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_path.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/path_annotation_stages.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/path_optimization_stages.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/path_segment_evaluator.h>

#include <cstddef>
#include <vector>

namespace beyond_the_stars {

NavigationPathSegmentEvaluation NavigationPathPostProcessor::evaluateSegment(
    const Volume& volume, Vec3 start, Vec3 end, const QueryOptions& options) {
    return post_processing_detail::PathSegmentEvaluator::evaluate(volume, start, end, options);
}

bool NavigationPathPostProcessor::validate(const Path& path,
                                           const Volume& volume,
                                           const QueryOptions& options,
                                           std::size_t* validationSamples) {
    return post_processing_detail::PathSegmentEvaluator::validate(
        path, volume, options, validationSamples);
}

bool NavigationPathPostProcessor::process(Path& path,
                                          const Volume& volume,
                                          const QueryOptions& options) {
    // This optimizer proves occupancy in one Volume, not provider-local Ground support
    // or action execution. Leave semantic paths intact for the MotionPlan pipeline.
    if (path.points.empty() || !path.discontinuities.empty() || !path.topology.empty())
        return false;
    const std::vector<PathPoint> raw = path.points;
    path.postProcess = {};
    path.postProcess.rawPointCount = raw.size();

    post_processing_detail::PathOptimizationStages::shortcut(path, volume, options);
    post_processing_detail::PathOptimizationStages::smooth(path, volume, options);
    if (!validate(path, volume, options, &path.postProcess.validationSamples)) {
        path.points = raw;
        path.postProcess.revertedToRawPath = true;
        if (!validate(path, volume, options, &path.postProcess.validationSamples))
            return false;
    }

    path.postProcess.finalPointCount = path.points.size();
    post_processing_detail::PathAnnotationStages::buildCorridor(path, volume, options);
    post_processing_detail::PathAnnotationStages::annotateTrajectory(path, volume, options);
    path.length = pathLength(path);
    return true;
}

} // namespace beyond_the_stars
