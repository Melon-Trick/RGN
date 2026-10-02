#include "generator.h"

namespace rgn_editor::scene_geometry {
Geometry ramp(int) {
    Geometry result;
    const Vec3 a{-.5F, -.5F, 0}, b{.5F, -.5F, 0}, c{.5F, .5F, 0}, d{-.5F, .5F, 0}, e{-.5F, .5F, 1},
        f{.5F, .5F, 1};
    result = {
        {a, b, f}, {a, f, e}, {a, d, c}, {a, c, b}, {d, e, f}, {d, f, c}, {a, e, d}, {b, c, f}};
    return result;
}
} // namespace rgn_editor::scene_geometry
