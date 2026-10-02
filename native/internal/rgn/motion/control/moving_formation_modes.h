#pragma once
#include <rgn/motion/control/navigation_moving_formation.h>

namespace rgn::moving_formation_detail {
using WidthMode = float (*)(float requested, float measured);
[[nodiscard]] float rigidWidth(float requested, float measured);
[[nodiscard]] float adaptiveWidth(float requested, float measured);
[[nodiscard]] WidthMode widthMode(NavigationMovingFormationMode mode);
} // namespace rgn::moving_formation_detail
