#include <nav3d/nav3d.hpp>

#include <cstdlib>

int main() {
    using namespace nav3d;
    TriangleSoup floor({
        {{-2.0F,0.0F,-2.0F},{-2.0F,0.0F,2.0F},{2.0F,0.0F,2.0F}},
        {{-2.0F,0.0F,-2.0F},{2.0F,0.0F,2.0F},{2.0F,0.0F,-2.0F}},
    });
    const auto result = GroundNavigation{}.rasterize(floor, {{-2.0F,-1.0F,-2.0F},{2.0F,1.0F,2.0F}});
    if (!result || result.field.triangleCount != 2 || result.field.width <= 0 || result.field.depth <= 0) return EXIT_FAILURE;
    return result.field.walkableTriangleCount == 2 && result.field.spanCount > 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
