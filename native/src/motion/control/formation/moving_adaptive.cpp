#include <rgn/motion/control/moving_formation_modes.h>

#include <algorithm>

namespace rgn::moving_formation_detail {
float adaptiveWidth(float requested, float measured) {
    return requested > 0 ? std::min(requested, measured) : measured;
}
} // namespace rgn::moving_formation_detail
