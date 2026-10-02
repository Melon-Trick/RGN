#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/query/navigation_spatial_query.h>
#include <rgn/world/raycasting/navigation_raycaster.h>
#include <rgn/world/volume/volume.h>
#include <rgn/world/volume/volume_builder.h>

#include <array>
#include <memory_resource>

// Exercise installed narrow World headers without the product or Engine umbrella.
int main() {
    using namespace rgn;
    const auto result = VolumeBuilder{}.buildEmpty({{0, 0, 0}, {4, 4, 4}});
    if (!result)
        return 1;
    const Vec3 start{1, 1, 1};
    const Vec3 end{3, 3, 3};
    std::array<Int3, 26> storage;
    const auto neighbours = result.volume->freeNeighbours({1, 1, 1}, storage);
    NavigationSpatialQuerySettings settings;
    settings.scratch = std::pmr::null_memory_resource();
    return NavigationSpatialQuery::navigable(*result.volume, start)
                   && NavigationSpatialQuery::project(*result.volume, start, settings).has_value()
                   && NavigationRaycaster::lineOfSight(*result.volume, start, end)
                   && neighbours.size() == 26 && neighbours.data() == storage.data()
               ? 0
               : 1;
}
