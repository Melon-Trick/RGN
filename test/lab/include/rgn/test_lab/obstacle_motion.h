#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

namespace rgn::test_lab {

struct ObstacleSettings;
class Terrain;

struct ObstacleSweep {
    Vec3 center{};
    Vec3 halfExtents{};
};

[[nodiscard]] Vec3
sampleObstaclePosition(const Terrain& terrain, const ObstacleSettings& settings, float time);
[[nodiscard]] ObstacleSweep sampleObstacleSweep(const Terrain& terrain,
                                                const ObstacleSettings& settings,
                                                float time,
                                                float horizonSeconds);

} // namespace rgn::test_lab
