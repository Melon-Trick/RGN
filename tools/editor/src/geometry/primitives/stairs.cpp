#include "generator.h"

namespace rgn_editor::scene_geometry {
Geometry stairs(int segments) {
    Geometry result;
    for (int i = 0; i < segments; ++i) {
        const float low = static_cast<float>(i) / static_cast<float>(segments);
        const float high = static_cast<float>(i + 1) / static_cast<float>(segments);
        appendBox(result, {-.5F, low - .5F, 0}, {.5F, high - .5F, high});
    }
    return result;
}
} // namespace rgn_editor::scene_geometry
