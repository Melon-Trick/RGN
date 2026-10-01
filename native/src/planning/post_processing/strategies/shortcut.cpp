#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_cost.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_strategy.h>
#include <beyond_the_stars/planning/post_processing/path_segment_evaluator.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <utility>
#include <vector>

namespace beyond_the_stars::post_processing_detail {

void shortcutPath(Path& path, const Volume& volume, const QueryOptions& options) {
    if (!options.postProcessing.shortcutPath || path.points.size() < 3)
        return;

    const std::vector<PathPoint> source = path.points;
    std::vector<float> prefixCost(source.size());
    for (std::size_t index = 1; index < source.size(); ++index) {
        const auto edge = PathSegmentEvaluator::evaluate(
            volume, source[index - 1].position, source[index].position, options);
        path.postProcess.validationSamples += edge.validationSamples;
        if (!edge.valid)
            return;
        prefixCost[index] = prefixCost[index - 1] + edge.cost;
    }

    std::vector<PathPoint> reduced;
    reduced.reserve(source.size());
    reduced.push_back(source.front());
    std::size_t anchor{};
    while (anchor + 1 < source.size()) {
        std::size_t selected = anchor + 1;
        for (std::size_t candidate = source.size() - 1; candidate > anchor + 1; --candidate) {
            ++path.postProcess.shortcutAttempts;
            const auto direct = PathSegmentEvaluator::evaluate(
                volume, source[anchor].position, source[candidate].position, options);
            path.postProcess.validationSamples += direct.validationSamples;
            const float replaced = prefixCost[candidate] - prefixCost[anchor];
            if (!direct.valid || !acceptsOptimizationCost(direct.cost, replaced, options))
                continue;
            selected = candidate;
            ++path.postProcess.acceptedShortcuts;
            break;
        }
        reduced.push_back(source[selected]);
        anchor = selected;
    }
    path.points = std::move(reduced);
}

} // namespace beyond_the_stars::post_processing_detail
