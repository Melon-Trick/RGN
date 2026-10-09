#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/motion/control/formation/moving/work.h>

#include <array>
#include <utility>

#include "rgn/motion/control/navigation_moving_formation.h"
namespace rgn::moving_formation_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable modes{
    std::array{std::pair{NavigationMovingFormationExecution::restAtKnots, &executeStopped},
               std::pair{NavigationMovingFormationExecution::continuous, &executeContinuous}}};
}
Executor executor(NavigationMovingFormationExecution mode) noexcept {
    const auto* found = modes.find(mode);
    return found ? *found : nullptr;
}
} // namespace rgn::moving_formation_detail
