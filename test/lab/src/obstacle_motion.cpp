#include <rgn/navigation/foundation/math_constants.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <cmath>
#include <limits>

namespace rgn::test_lab {

Vec3 sampleObstaclePosition(const Terrain& terrain, const ObstacleSettings& settings, float time) {
    const auto phase = math::tau * (time / settings.periodSeconds + settings.phaseFraction);
    float wave{};
    if (std::isfinite(phase))
        wave = std::sin(phase);
    else if (settings.travelDistance != 0)
        wave = std::numeric_limits<float>::quiet_NaN();
    // A stationary obstacle needs no representable phase. Moving targets with
    // an invalid phase remain nonfinite proposals for the host to refuse.
    auto position =
        settings.center
        + settings.travelAxis.normalized() * (wave * settings.travelDistance);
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

} // namespace rgn::test_lab
