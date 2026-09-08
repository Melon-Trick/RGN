#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

namespace beyond_the_stars {
class GeometryProvider;
class GroundNavigationStream;
struct GroundBuildSettings;
struct GroundStreamingSettings;
struct GroundStreamingUpdate;

namespace engine_detail {
struct NavigationEngineState;
struct TemporaryObstacleRecord;

// Private Engine publication boundary. The caller owns operationMutex and commits observation
// metadata only after this operation succeeds. A true result means Volume ownership changed.
struct TemporaryObstaclePublication {
    static bool replace(NavigationEngineState& state,
                        TemporaryObstacleRecord& obstacle,
                        Aabb bounds,
                        bool integrated);
#if defined(BEYONDTHESTARS_HAS_GROUND)
    // Caller holds operationMutex. Combine the immutable host source with current obstacles for
    // both host synchronization and maintenance; never store generated boxes in the host source.
    static GroundStreamingUpdate synchronizeGround(const NavigationEngineState& state,
                                                   const GroundNavigationStream& stream,
                                                   const GeometryProvider& source,
                                                   Aabb bounds,
                                                   const GroundBuildSettings& build,
                                                   const GroundStreamingSettings& streaming);
#endif
};
} // namespace engine_detail
} // namespace beyond_the_stars
