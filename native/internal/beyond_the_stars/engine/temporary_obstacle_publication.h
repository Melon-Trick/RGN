#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars::engine_detail {
struct NavigationEngineState;
struct TemporaryObstacleRecord;

// Private Engine publication boundary. The caller owns operationMutex and commits observation
// metadata only after this operation succeeds. A true result means Volume ownership changed.
struct TemporaryObstaclePublication {
    static bool replace(NavigationEngineState& state,
                        TemporaryObstacleRecord& obstacle,
                        Aabb bounds,
                        bool integrated);
};
} // namespace beyond_the_stars::engine_detail
