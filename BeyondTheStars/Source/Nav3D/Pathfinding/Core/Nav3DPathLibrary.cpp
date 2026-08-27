#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathLibrary.h>

namespace beyond_the_stars {

PathResult Nav3DPathLibrary::findPath(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) {
    return Nav3DVolumePathfinder{}.find(volume, start, goal, options);
}

PathResult Nav3DPathLibrary::findPath(
    std::span<const std::shared_ptr<Volume>> volumes, Vec3 start, Vec3 goal,
    const QueryOptions& options, float maximumInterVolumeGap) {
    return Nav3DPathCoordinator{}.find(
        volumes, start, goal, options, maximumInterVolumeGap);
}

} // namespace beyond_the_stars
