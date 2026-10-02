#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/post_processing/path_optimization_stages.h>
#include <rgn/planning/post_processing/path_optimization_strategy.h>
#include <rgn/world/volume/volume.h>

#include <array>

namespace rgn::post_processing_detail {

void PathOptimizationStages::apply(Path& path, const Volume& volume, const QueryOptions& options) {
    // Pipeline ordering is composition, independent of each implementation's rules.
    constexpr std::array pipeline{PathOptimizationAlgorithm::shortcut,
                                  PathOptimizationAlgorithm::uniformCatmullRom};
    for (const auto algorithm : pipeline)
        pathOptimizationStrategy(algorithm)(path, volume, options);
}

} // namespace rgn::post_processing_detail
