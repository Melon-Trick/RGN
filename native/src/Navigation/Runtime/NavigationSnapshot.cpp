#include <BeyondTheStars/Navigation/Runtime/NavigationSnapshot.h>

namespace beyond_the_stars {

NavigationSnapshot::NavigationSnapshot(
    std::uint64_t generation,
    std::vector<std::shared_ptr<const Volume>> volumes)
    : generation_(generation), volumes_(std::move(volumes)) {
    manifest_.reserve(volumes_.size());
    for (const auto& volume : volumes_)
        manifest_.push_back(
            {volume->id(), volume->revision(), volume->volumeBounds()});
    std::vector<NavigationConnectivityNode> nodes;
    nodes.reserve(volumes_.size());
    for (const auto& volume : volumes_)
        nodes.push_back({volume->id(), volume->volumeBounds(), {}});
    static_cast<void>(connectivityGraph_.rebuild(nodes));
}

PathResult NavigationSnapshot::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options,
    float maximumInterVolumeGap) const {
    std::vector<VolumeId> route;
    if (maximumInterVolumeGap == 0.0F) {
        const NavigationChunkRoute cached = connectivityGraph_.route(start, goal);
        route.assign(cached.chunks.begin(), cached.chunks.end());
    }
    return NavigationPathCoordinator{}.find(
        volumes_, start, goal, options, maximumInterVolumeGap, route);
}

MultiChunkRaycastHit NavigationSnapshot::raycast(
    Vec3 start, Vec3 end, float radius, bool collectTraversal) const {
    return NavigationMultiChunkRaycaster::trace(
        volumes_, start, end, radius, collectTraversal);
}

} // namespace beyond_the_stars
