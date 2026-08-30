#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/test_lab/obstacle_motion.h>
#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/test_lab/terrain.h>

#include <cmath>

namespace beyond_the_stars::test_lab {

Vec3 sampleObstaclePosition(const Terrain& terrain, const ObstacleSettings& settings, float time) {
    const auto phase = math::tau * (time / settings.periodSeconds + settings.phaseFraction);
    auto position =
        settings.center
        + settings.travelAxis.normalized() * (std::sin(phase) * settings.travelDistance);
    position.z = terrain.height(position.x, position.y) + settings.halfExtents.z;
    return position;
}

ObstacleSweep sampleObstacleSweep(const Terrain& terrain,
                                  const ObstacleSettings& settings,
                                  float time,
                                  float horizonSeconds) {
    const auto current = sampleObstaclePosition(terrain, settings, time);
    const auto predicted = sampleObstaclePosition(terrain, settings, time + horizonSeconds);
    const auto displacement = predicted - current;
    return {current + displacement * 0.5F,
            settings.halfExtents
                + Vec3{0.5F * std::abs(displacement.x),
                       0.5F * std::abs(displacement.y),
                       0.5F * std::abs(displacement.z)}};
}

} // namespace beyond_the_stars::test_lab
