#include "generator.h"

namespace rgn_editor::scene_geometry {
Geometry bridge(int) {
    Geometry result;
    appendBox(result, {-.5F, -.5F, .85F}, {.5F, .5F, 1});
    appendBox(result, {-.5F, -.5F, 0}, {.5F, -.4F, .85F});
    appendBox(result, {-.5F, .4F, 0}, {.5F, .5F, .85F});
    return result;
}
} // namespace rgn_editor::scene_geometry
