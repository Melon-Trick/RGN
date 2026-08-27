#include <beyond_the_stars/beyond_the_stars.hpp>

#include <cstdlib>

int main() {
    using namespace beyond_the_stars;
    TriangleSoup floor({
        {{-2.0F,0.0F,-2.0F},{-2.0F,0.0F,2.0F},{2.0F,0.0F,2.0F}},
        {{-2.0F,0.0F,-2.0F},{2.0F,0.0F,2.0F},{2.0F,0.0F,-2.0F}},
    });
    const auto result = GroundNavigation{}.rasterize(floor, {{-2.0F,-1.0F,-2.0F},{2.0F,1.0F,2.0F}});
    if (!result || result.field.triangleCount != 2 || result.field.width <= 0 || result.field.depth <= 0) return EXIT_FAILURE;
    GroundBuildSettings limited;
    limited.maximumCellCount = 1;
    const auto rejected = GroundNavigation{}.rasterize(
        floor, {{-2.0F,-1.0F,-2.0F},{2.0F,1.0F,2.0F}}, limited);
    return result.field.walkableTriangleCount == 2 && result.field.spanCount > 0 &&
                   rejected.status == GroundBuildStatus::budgetExceeded
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}
