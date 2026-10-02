#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test/navigation_raycaster_test.h>
#include <rgn/world/raycasting/navigation_raycaster.h>
#include <rgn/world/volume/volume.h>

namespace rgn {

NavigationRaycasterTestResult
NavigationRaycasterTest::run(const Volume& volume, Vec3 start, Vec3 end, float radius) {
    NavigationRaycasterTestResult result;
    result.start = start;
    result.end = end;
    result.radius = radius;
    result.hit = NavigationRaycaster::trace(volume, start, end, radius, true);
    result.reachedEnd = !result.hit.blocked && result.hit.fraction >= 1.0F;
    return result;
}

} // namespace rgn
