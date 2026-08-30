#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/test/navigation_raycaster_test.h>

namespace beyond_the_stars {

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

} // namespace beyond_the_stars
