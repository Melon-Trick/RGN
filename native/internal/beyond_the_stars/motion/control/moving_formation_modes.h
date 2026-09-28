#pragma once
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>

namespace beyond_the_stars::moving_formation_detail {
using WidthMode = float (*)(float requested, float measured);
[[nodiscard]] float rigidWidth(float requested, float measured);
[[nodiscard]] float adaptiveWidth(float requested, float measured);
[[nodiscard]] WidthMode widthMode(NavigationMovingFormationMode mode);
} // namespace beyond_the_stars::moving_formation_detail
