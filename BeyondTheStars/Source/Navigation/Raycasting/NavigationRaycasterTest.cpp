#include <BeyondTheStars/Navigation/Raycasting/NavigationRaycasterTest.h>

namespace beyond_the_stars {

NavigationRaycasterTestResult NavigationRaycasterTest::run(
    const Volume& volume, Vec3 start, Vec3 end, float radius) {
    NavigationRaycasterTestResult result;
    result.start = start;
    result.end = end;
    result.radius = radius;
    result.hit = NavigationRaycaster::trace(volume, start, end, radius, true);
    result.reachedEnd = !result.hit.blocked && result.hit.fraction >= 1.0F;
    return result;
}

} // namespace beyond_the_stars
