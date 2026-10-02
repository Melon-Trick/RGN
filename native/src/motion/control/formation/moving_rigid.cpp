#include <rgn/motion/control/moving_formation_modes.h>

namespace rgn::moving_formation_detail {
float rigidWidth(float requested, float) {
    return requested;
}
} // namespace rgn::moving_formation_detail
