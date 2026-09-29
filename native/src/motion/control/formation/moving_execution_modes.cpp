#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>

#include <array>
#include <utility>

#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
namespace beyond_the_stars::moving_formation_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable modes{
    std::array{std::pair{NavigationMovingFormationExecution::restAtKnots, &executeStopped},
               std::pair{NavigationMovingFormationExecution::continuous, &executeContinuous}}};
}
Executor executor(NavigationMovingFormationExecution mode) noexcept {
    const auto* found = modes.find(mode);
    return found ? *found : nullptr;
}
} // namespace beyond_the_stars::moving_formation_detail
