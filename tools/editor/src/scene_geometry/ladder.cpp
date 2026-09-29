#include "generator.h"

namespace bts_editor::scene_geometry {
Geometry ladder(int segments) {
    Geometry result;
    appendBox(result, {-.5F, -.25F, 0}, {-.4F, .25F, 1});
    appendBox(result, {.4F, -.25F, 0}, {.5F, .25F, 1});
    for (int i = 0; i < segments; ++i) {
        const float z = static_cast<float>(i + 1) / static_cast<float>(segments + 1);
        appendBox(result, {-.4F, -.5F, z - .015F}, {.4F, .5F, z + .015F});
    }
    return result;
}
} // namespace bts_editor::scene_geometry
