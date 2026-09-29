#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/test_lab/terrain.h>

#include "generator.h"
namespace bts_editor::scene_geometry {
void appendBox(Geometry& result, Vec3 minimum, Vec3 maximum) {
    beyond_the_stars::test_lab::StaticBoxSettings settings;
    settings.center = (minimum + maximum) * .5F;
    settings.halfExtents = (maximum - minimum) * .5F;
    beyond_the_stars::test_lab::appendBoxGeometry(result, settings);
}
Geometry box(int) {
    Geometry result;
    appendBox(result, {-.5F, -.5F, 0}, {.5F, .5F, 1});
    return result;
}
} // namespace bts_editor::scene_geometry
