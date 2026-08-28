#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathLibrary.h>

namespace beyond_the_stars {

PathResult NavigationPathLibrary::findPath(
    const Volume& volume, Vec3 start, Vec3 goal, const QueryOptions& options) {
    return NavigationVolumePathfinder{}.find(volume, start, goal, options);
}

PathResult NavigationPathLibrary::findPath(
    std::span<const std::shared_ptr<Volume>> volumes, Vec3 start, Vec3 goal,
    const QueryOptions& options, float maximumInterVolumeGap) {
    return NavigationPathCoordinator{}.find(
        volumes, start, goal, options, maximumInterVolumeGap);
}

PathResult NavigationPathLibrary::findPath(
    std::span<const std::shared_ptr<const Volume>> volumes, Vec3 start,
    Vec3 goal, const QueryOptions& options, float maximumInterVolumeGap) {
    return NavigationPathCoordinator{}.find(
        volumes, start, goal, options, maximumInterVolumeGap);
}

} // namespace beyond_the_stars
