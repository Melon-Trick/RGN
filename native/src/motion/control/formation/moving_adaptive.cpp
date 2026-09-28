#include <beyond_the_stars/motion/control/moving_formation_modes.h>

#include <algorithm>

namespace beyond_the_stars::moving_formation_detail {
float adaptiveWidth(float requested, float measured) {
    return requested > 0 ? std::min(requested, measured) : measured;
}
} // namespace beyond_the_stars::moving_formation_detail
