#include <beyond_the_stars/framework/dispatch/static_algorithm_table.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/planning/incremental/search_policy.h>

#include <array>
#include <utility>

namespace beyond_the_stars::incremental_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable policies{
    std::array{std::pair{IncrementalAlgorithm::reverseLpa, &reverseLpaPreparation},
               std::pair{IncrementalAlgorithm::dStarLite, &dStarLitePreparation},
               std::pair{IncrementalAlgorithm::batchBellmanFord, &batchBellmanFordPreparation}}};
}
SearchPolicy searchPolicy(IncrementalAlgorithm algorithm) noexcept {
    const auto* selected = policies.find(algorithm);
    return selected ? *selected : nullptr;
}
} // namespace beyond_the_stars::incremental_detail
