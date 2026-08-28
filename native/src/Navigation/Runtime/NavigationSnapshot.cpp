#include <BeyondTheStars/Navigation/Runtime/NavigationSnapshot.h>

namespace beyond_the_stars {

NavigationSnapshot::NavigationSnapshot(
    std::uint64_t generation, std::vector<std::shared_ptr<Volume>> volumes)
    : generation_(generation), volumes_(std::move(volumes)) {
    manifest_.reserve(volumes_.size());
    for (const auto& volume : volumes_)
        manifest_.push_back(
            {volume->id(), volume->revision(), volume->volumeBounds()});
}

PathResult NavigationSnapshot::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options,
    float maximumInterVolumeGap) const {
    return NavigationPathCoordinator{}.find(
        volumes_, start, goal, options, maximumInterVolumeGap);
}

MultiChunkRaycastHit NavigationSnapshot::raycast(
    Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    return NavigationMultiChunkRaycaster::trace(
        volumes_, start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
