#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/planning/coordination/arrival/arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

namespace rgn {
NavigationArrivalLayoutResult
proposeNavigationArrivalRegion(NavigationArrivalLayoutAlgorithm algorithm,
                               NavigationArrivalParticipants participants,
                               std::size_t self,
                               std::size_t option,
                               std::size_t maximumOptions,
                               float margin) noexcept {
    static constexpr foundation_detail::StaticAlgorithmTable strategies(std::array{std::pair{
        NavigationArrivalLayoutAlgorithm::tangentGrid,
        static_cast<planning_detail::ArrivalLayoutStrategy>(&planning_detail::gridArrivalLayout)}});
    if (const auto* strategy = strategies.find(algorithm))
        return (*strategy)({participants, self, option, maximumOptions, margin});
    return {NavigationArrivalLayoutStatus::unsupportedAlgorithm, std::nullopt};
}
} // namespace rgn
