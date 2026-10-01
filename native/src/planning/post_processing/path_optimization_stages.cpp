#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_stages.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_strategy.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>

namespace beyond_the_stars::post_processing_detail {

void PathOptimizationStages::apply(Path& path, const Volume& volume, const QueryOptions& options) {
    // Pipeline ordering is composition, independent of each implementation's rules.
    constexpr std::array pipeline{PathOptimizationAlgorithm::shortcut,
                                  PathOptimizationAlgorithm::uniformCatmullRom};
    for (const auto algorithm : pipeline)
        pathOptimizationStrategy(algorithm)(path, volume, options);
}

} // namespace beyond_the_stars::post_processing_detail
