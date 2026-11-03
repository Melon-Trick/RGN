#include <rgn/test_lab/geometry/box.h>

#include "generator.h"
namespace rgn_editor::scene_geometry {
void appendBox(Geometry& result, Vec3 minimum, Vec3 maximum) {
    rgn::test_lab::StaticBoxSettings settings;
    settings.center = (minimum + maximum) * .5F;
    settings.halfExtents = (maximum - minimum) * .5F;
    rgn::test_lab::appendBoxGeometry(result, settings);
}
Geometry box(int) {
    Geometry result;
    appendBox(result, {-.5F, -.5F, 0}, {.5F, .5F, 1});
    return result;
}
} // namespace rgn_editor::scene_geometry
