#include <BeyondTheStars/Nav3D/Raycasting/Nav3DRaycasterTest.h>

namespace beyond_the_stars {

Nav3DRaycasterTestResult Nav3DRaycasterTest::run(
    const Volume& volume, Vec3 start, Vec3 end, float radius) {
    Nav3DRaycasterTestResult result;
    result.start = start;
    result.end = end;
    result.radius = radius;
    result.hit = Nav3DRaycaster::trace(volume, start, end, radius, true);
    result.reachedEnd = !result.hit.blocked && result.hit.fraction >= 1.0F;
    return result;
}

} // namespace beyond_the_stars
