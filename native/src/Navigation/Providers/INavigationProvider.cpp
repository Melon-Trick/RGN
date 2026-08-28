#include <BeyondTheStars/Navigation/Providers/INavigationProvider.h>

namespace beyond_the_stars {

PathResult VolumeNavigationProvider::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!volume_)
        return {PathStatus::invalidRequest, {}, "volume provider has no volume"};
    return NavigationPathLibrary::findPath(*volume_, start, goal, options);
}

} // namespace beyond_the_stars
