#include <beyond_the_stars/framework/dispatch/static_algorithm_table.h>
#include <beyond_the_stars/planning/post_processing/path_optimization_strategy.h>

#include <array>
#include <utility>

namespace beyond_the_stars::post_processing_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable strategies{
    std::array{std::pair{PathOptimizationAlgorithm::shortcut, &shortcutPath},
               std::pair{PathOptimizationAlgorithm::uniformCatmullRom, &smoothUniformCatmullRom}}};
} // namespace

PathOptimizationStrategy pathOptimizationStrategy(PathOptimizationAlgorithm algorithm) noexcept {
    const auto* selected = strategies.find(algorithm);
    return selected ? *selected : nullptr;
}

} // namespace beyond_the_stars::post_processing_detail
