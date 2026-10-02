#include <beyond_the_stars/motion/control/moving_formation_modes.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>

#include <array>
#include <utility>

namespace beyond_the_stars::moving_formation_detail {
namespace {
constexpr std::array<std::pair<NavigationMovingFormationMode, WidthMode>, 2> modes{
    {std::pair{NavigationMovingFormationMode::rigid, &rigidWidth},
     std::pair{NavigationMovingFormationMode::adaptive, &adaptiveWidth}}};
}
WidthMode widthMode(NavigationMovingFormationMode mode) {
    for (const auto& entry : modes)
        if (entry.first == mode)
            return entry.second;
    return nullptr;
}
} // namespace beyond_the_stars::moving_formation_detail
