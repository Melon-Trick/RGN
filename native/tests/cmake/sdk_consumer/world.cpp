#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/query/navigation_spatial_query.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

// Exercise installed narrow World headers without the product or Engine umbrella.
int main() {
    using namespace beyond_the_stars;
    const auto result = VolumeBuilder{}.buildEmpty({{0, 0, 0}, {4, 4, 4}});
    if (!result)
        return 1;
    const Vec3 start{1, 1, 1};
    const Vec3 end{3, 3, 3};
    return NavigationSpatialQuery::navigable(*result.volume, start)
                   && NavigationRaycaster::lineOfSight(*result.volume, start, end)
               ? 0
               : 1;
}
