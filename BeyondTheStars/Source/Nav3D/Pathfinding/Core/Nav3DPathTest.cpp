#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathTest.h>

#include <cmath>

namespace beyond_the_stars {

Nav3DPathTestResult Nav3DPathTest::run(
    const Volume& volume, Vec3 start, Vec3 target,
    const QueryOptions& options, float endpointTolerance) {
    Nav3DPathTestResult result;
    result.query = Nav3DPathLibrary::findPath(volume, start, target, options);
    result.endpointError = result.query.path.points.empty()
                               ? std::numeric_limits<float>::infinity()
                               : distance(result.query.path.points.back().position, target);
    result.reachedTarget = std::isfinite(endpointTolerance) && endpointTolerance >= 0.0F &&
                           result.query.status == PathStatus::success &&
                           result.endpointError <= endpointTolerance;
    return result;
}

} // namespace beyond_the_stars
