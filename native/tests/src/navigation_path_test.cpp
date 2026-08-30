#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_planner.h>
#include <beyond_the_stars/navigation/pathfinding/core/query_options.h>
#include <beyond_the_stars/test/navigation_path_test.h>

#include <cmath>
#include <limits>

namespace beyond_the_stars {

NavigationPathTestResult NavigationPathTest::run(const Volume& volume,
                                                 Vec3 start,
                                                 Vec3 target,
                                                 const QueryOptions& options,
                                                 float endpointTolerance) {
    NavigationPathTestResult result;
    result.query = NavigationPlanner::findPath(volume, start, target, options);
    result.endpointError = result.query.path.points.empty()
                               ? std::numeric_limits<float>::infinity()
                               : distance(result.query.path.points.back().position, target);
    result.reachedTarget = std::isfinite(endpointTolerance) && endpointTolerance >= 0.0F
                           && result.query.status == PathStatus::success
                           && result.endpointError <= endpointTolerance;
    return result;
}

} // namespace beyond_the_stars
