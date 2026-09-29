#pragma once
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <array>
#include <utility>
namespace beyond_the_stars::compute_detail {
inline constexpr std::array supportedModes{
    std::pair{IncrementalAlgorithm::reverseLpa, NavigationComputeBackend::cpu},
    std::pair{IncrementalAlgorithm::dStarLite, NavigationComputeBackend::cpu},
    std::pair{IncrementalAlgorithm::batchBellmanFord, NavigationComputeBackend::cpu},
    std::pair{IncrementalAlgorithm::batchBellmanFord, NavigationComputeBackend::vulkan}};
inline bool supports(IncrementalAlgorithm algorithm, NavigationComputeBackend backend) {
    return std::find(supportedModes.begin(), supportedModes.end(), std::pair{algorithm, backend})
           != supportedModes.end();
}
} // namespace beyond_the_stars::compute_detail
