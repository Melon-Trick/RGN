#include <BeyondTheStars/Nav3D/Providers/INavigationProvider.h>

namespace beyond_the_stars {

PathResult Nav3DSVOProvider::findPath(
    Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!volume_)
        return {PathStatus::invalidRequest, {}, "SVO provider has no volume"};
    return Nav3DPathLibrary::findPath(*volume_, start, goal, options);
}

} // namespace beyond_the_stars
